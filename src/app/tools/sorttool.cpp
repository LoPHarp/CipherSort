// LoPHarp · CipherSort
#include "tools/sorttool.h"
#include "model/document.h"

#include <QFutureWatcher>
#include <QRandomGenerator>
#include <QtConcurrent>

SortTool::SortTool(QObject *parent)
    : QObject(parent)
{
    m_delay.setSingleShot(true);
    m_delay.setInterval(90);
    connect(&m_delay, &QTimer::timeout, this, &SortTool::recompute);
}

void SortTool::setDocument(Document *document)
{
    if (m_document)
        disconnect(m_document, nullptr, this, nullptr), disconnect(m_document->model(), nullptr, this, nullptr);
    m_document = document;
    if (document) {
        connect(document, &Document::textChanged, this, &SortTool::refresh);
        connect(document, &Document::stateChanged, this, &SortTool::refresh);
        connect(document->model(), &LineModel::selectionChanged, this, [this] {
            if (m_onlySelected)
                refresh();
        });
    }
    recompute();
}

void SortTool::setTitles(const QString &duplicates, const QString &other, const QString &locale)
{
    m_duplicatesTitle = duplicates;
    m_otherTitle = other;
    m_locale = locale;
    refresh();
}

void SortTool::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    emit activeChanged();
    if (active)
        refresh();
}

void SortTool::setOrderBy(int v)
{
    // choosing "random" again shuffles again
    if (v == int(cs::OrderBy::Random))
        m_seed = QRandomGenerator::global()->generate();
    if (v == m_orderBy)
        refresh();
    set(m_orderBy, v);
}

void SortTool::refresh()
{
    if (m_active)
        m_delay.start();
}

cs::SortOptions SortTool::options() const
{
    cs::SortOptions o;
    o.groupBy = cs::GroupBy(m_groupBy);
    o.prefixLength = m_prefixLength;
    o.separator = m_separator == "\\t" ? QStringLiteral("\t") : m_separator;
    o.column = m_column;
    o.groupOrder = cs::GroupOrder(m_groupOrder);
    o.orderBy = cs::OrderBy(m_orderBy);
    o.descending = m_descending;
    o.seed = m_seed;
    o.duplicates = cs::Duplicates(m_duplicates);
    o.sameWhen = cs::SameWhen(m_sameWhen);
    o.matchCase = m_matchCase;
    o.trim = m_trim;
    o.dropEmpty = m_dropEmpty;
    o.headers = m_headers;
    o.locale = m_locale;
    if (!m_duplicatesTitle.isEmpty())
        o.duplicatesTitle = m_duplicatesTitle;
    if (!m_otherTitle.isEmpty())
        o.otherTitle = m_otherTitle;
    return o;
}

bool SortTool::useSelection() const
{
    return m_onlySelected && m_document && m_document->model()->selectedCount() > 1;
}

void SortTool::recompute()
{
    const int generation = ++m_generation;
    if (!m_document || m_document->state() == Document::Locked) {
        take({}, {});
        return;
    }
    const QStringList input = m_document->linesOrSelected(useSelection());
    if (input.size() <= 2000) { // instantly, without a flash of the old preview
        take(input, cs::sortLines(input, options()));
        return;
    }
    auto *watcher = new QFutureWatcher<cs::SortResult>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, generation, input] {
        watcher->deleteLater();
        if (generation == m_generation)
            take(input, watcher->result());
    });
    watcher->setFuture(QtConcurrent::run([input, o = options()] { return cs::sortLines(input, o); }));
}

void SortTool::take(const QStringList &input, const cs::SortResult &result)
{
    m_result = result;
    m_before = int(input.size());
    m_after = int(result.lines.size());
    m_changes = result.lines != input;
    m_moved = 0;
    int data = 0;
    for (int i = 0; i < result.origin.size(); ++i)
        if (result.origin[i] >= 0)
            m_moved += result.origin[i] != data++;

    // a readable number of wires, spread evenly over the list
    constexpr int kWires = 150;
    m_strands.clear();
    const float n = float(std::max<qsizetype>(1, input.size() - 1));
    const float m = float(std::max<qsizetype>(1, result.lines.size() - 1));
    const qsizetype wires = result.lines.size() + result.removed.size();
    const double step = std::max(1.0, double(wires) / kWires);
    const bool grouped = result.groups.size() > 1;
    for (double at = 0; at < double(wires); at += step) {
        const auto i = qsizetype(at);
        Strand s;
        if (i < result.lines.size()) {
            if (result.origin[i] < 0)
                continue;
            s.from = float(result.origin[i]) / n;
            s.to = float(i) / m;
            s.group = grouped ? result.groupOf[i] : -1;
        } else {
            s.from = s.to = float(result.removed[i - result.lines.size()]) / n;
            s.dropped = true;
        }
        m_strands.push_back(s);
    }
    emit previewChanged();
}

int SortTool::groupCount() const
{
    return m_groupBy == int(cs::GroupBy::None) ? 0 : int(m_result.groups.size()) - (m_result.groups.isEmpty() ? 0 : m_result.groups.last().isDuplicates);
}

QVariantList SortTool::groups() const
{
    QVariantList list;
    if (m_groupBy == int(cs::GroupBy::None))
        return list;
    for (int i = 0; i < std::min<qsizetype>(m_result.groups.size(), 200); ++i) {
        const cs::SortedGroup &g = m_result.groups[i];
        list << QVariantMap{{"name", g.name.left(60)}, {"count", g.count}, {"index", i}, {"copies", g.isDuplicates}};
    }
    return list;
}

void SortTool::apply()
{
    if (!m_document || m_document->isBusy() || m_document->state() == Document::Locked)
        return;
    m_delay.stop();
    ++m_generation;
    const bool selected = useSelection();
    const QStringList input = m_document->linesOrSelected(selected);
    const cs::SortResult result = cs::sortLines(input, options());
    take(input, result);
    const int groupsFound = groupCount();
    m_document->applySort(result, selected);
    emit applied(int(input.size()), int(result.lines.size()), groupsFound, int(result.removed.size()));
}

void SortTool::preset(const QString &name)
{
    m_descending = m_matchCase = false;
    m_groupOrder = 0;
    m_duplicates = 0;
    m_sameWhen = 0;
    m_headers = false;
    m_groupBy = 0;
    m_orderBy = 1;
    if (name == "sites") {
        m_groupBy = int(cs::GroupBy::Site);
        m_groupOrder = int(cs::GroupOrder::BySize);
        m_duplicates = int(cs::Duplicates::Remove);
        m_sameWhen = int(cs::SameWhen::SameLink);
        m_headers = true;
    } else if (name == "clean") {
        m_orderBy = 0;
        m_duplicates = int(cs::Duplicates::Remove);
        m_sameWhen = int(cs::SameWhen::IgnoreCase);
    } else if (name == "letters") {
        m_groupBy = int(cs::GroupBy::FirstLetter);
        m_headers = true;
    } else if (name == "numbers") {
        m_orderBy = int(cs::OrderBy::Number);
    }
    emit optionsChanged();
    recompute();
}
