// LoPHarp · CipherSort
#include "tools/linktool.h"
#include "model/document.h"
#include "text/links.h"

#include <QDesktopServices>
#include <QHash>
#include <QSettings>
#include <algorithm>

LinkTool::LinkTool(QObject *parent)
    : QObject(parent)
    , m_browsers(installedBrowsers())
{
    const QSettings settings;
    const QString saved = settings.value("links/browser").toString();
    for (int i = 0; i < m_browsers.size(); ++i)
        if (m_browsers[i].name == saved)
            m_browser = i;
    m_private = settings.value("links/private", false).toBool();
    m_pause = settings.value("links/pause", 150).toInt();
    m_delay.setSingleShot(true);
    m_delay.setInterval(120);
    m_selectionDelay.setSingleShot(true);
    m_selectionDelay.setInterval(60);
    m_opener.setSingleShot(true);
    connect(&m_delay, &QTimer::timeout, this, &LinkTool::recount);
    connect(&m_selectionDelay, &QTimer::timeout, this, &LinkTool::recountSelection);
    connect(&m_opener, &QTimer::timeout, this, &LinkTool::openNext);
}

void LinkTool::setDocument(Document *document)
{
    if (m_document)
        disconnect(m_document, nullptr, this, nullptr), disconnect(m_document->model(), nullptr, this, nullptr);
    m_document = document;
    if (document) {
        connect(document, &Document::textChanged, this, [this] { if (m_active) m_delay.start(); });
        connect(document->model(), &LineModel::selectionChanged, this, [this] { if (m_active) m_selectionDelay.start(); });
    }
    if (m_active)
        recount();
}

void LinkTool::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    emit settingsChanged();
    if (active)
        recount();
}

void LinkTool::recount()
{
    QHash<QString, int> counts;
    m_total = 0;
    if (m_document && m_document->state() != Document::Locked) {
        for (const QString &line : m_document->lines()) {
            for (const cs::Link &l : cs::findLinks(line)) {
                ++counts[l.site];
                ++m_total;
            }
        }
    }
    QList<std::pair<QString, int>> order(counts.keyValueBegin(), counts.keyValueEnd());
    std::sort(order.begin(), order.end(), [](const auto &a, const auto &b) { return a.second != b.second ? a.second > b.second : a.first < b.first; });
    m_sites.clear();
    for (int i = 0; i < std::min<qsizetype>(order.size(), 300); ++i)
        m_sites << QVariantMap{{"site", order[i].first}, {"count", order[i].second}};
    emit sitesChanged();
    recountSelection();
}

void LinkTool::recountSelection()
{
    int n = 0;
    if (m_document && m_document->state() != Document::Locked)
        n = int(linksOf(m_document->model()->selectedLines()).size());
    if (n != m_selected) {
        m_selected = n;
        emit selectionChanged();
    }
}

QStringList LinkTool::linksOf(const QList<int> &lines) const
{
    QStringList result;
    for (const int i : lines)
        for (const cs::Link &l : cs::findLinks(m_document->lines()[i]))
            result << l.url;
    return result;
}

void LinkTool::selectSite(const QString &site)
{
    if (!m_document)
        return;
    QList<int> chosen;
    for (int i = 0; i < m_document->lines().size(); ++i)
        for (const cs::Link &l : cs::findLinks(m_document->lines()[i]))
            if (l.site == site) {
                chosen << i;
                break;
            }
    m_document->model()->selectLines(chosen);
}

QString LinkTool::selectedLinks() const
{
    return m_document ? linksOf(m_document->model()->selectedLines()).join('\n') : QString();
}

void LinkTool::openSelected()
{
    if (!m_document || !m_queue.isEmpty())
        return;
    m_queue = linksOf(m_document->model()->selectedLines());
    m_queue.removeDuplicates();
    m_opened = 0;
    emit openingChanged();
    openNext();
}

void LinkTool::openLine(int line)
{
    if (!m_document || !m_queue.isEmpty() || line < 0 || line >= m_document->lines().size())
        return;
    m_queue = linksOf({line});
    m_opened = 0;
    emit openingChanged();
    openNext();
}

void LinkTool::openNext()
{
    if (m_opened >= m_queue.size()) {
        const int count = m_opened;
        m_queue.clear();
        m_opened = 0;
        emit openingChanged();
        if (count)
            emit opened(count);
        return;
    }
    const QUrl url(m_queue[m_opened]);
    bool ok = isSafeLink(url);
    if (ok) {
        // without a chosen browser a private window needs one that has it
        const int index = m_browser < 0 && m_private && !m_browsers.isEmpty() ? 0 : m_browser;
        ok = index >= 0 ? openInBrowser(m_browsers[index], url, m_private) : !m_private && QDesktopServices::openUrl(url);
    }
    if (!ok) {
        stop();
        emit openFailed();
        return;
    }
    ++m_opened;
    emit openingChanged();
    m_opener.start(m_pause);
}

void LinkTool::stop()
{
    m_opener.stop();
    m_queue.clear();
    m_opened = 0;
    emit openingChanged();
}

QStringList LinkTool::browserNames() const
{
    QStringList names;
    for (const Browser &b : m_browsers)
        names << b.name;
    return names;
}

void LinkTool::setBrowser(int index)
{
    if (index == m_browser || index >= m_browsers.size())
        return;
    m_browser = index;
    QSettings().setValue("links/browser", index < 0 ? QString() : m_browsers[index].name);
    emit settingsChanged();
}

void LinkTool::setPrivate(bool on)
{
    if (on == m_private)
        return;
    m_private = on;
    QSettings().setValue("links/private", on);
    emit settingsChanged();
}

void LinkTool::setPause(int ms)
{
    if (ms == m_pause)
        return;
    m_pause = std::clamp(ms, 50, 5000);
    QSettings().setValue("links/pause", m_pause);
    emit settingsChanged();
}
