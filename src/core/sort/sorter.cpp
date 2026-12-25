// LoPHarp · CipherSort
#include "sort/sorter.h"
#include "sort/keys.h"
#include "text/links.h"

#include <QCollator>
#include <QHash>
#include <QLocale>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTextBoundaryFinder>
#include <algorithm>
#include <limits>
#include <numeric>
#include <vector>

namespace cs {
namespace {

struct Item
{
    QString text;
    int origin;
};

QString firstLetters(const QString &text, int count)
{
    // whole letters, so an accent or an emoji is never cut in half
    QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, text);
    int end = 0;
    for (int i = 0; i < count; ++i) {
        const int next = int(finder.toNextBoundary());
        if (next < 0)
            break;
        end = next;
    }
    return text.left(end);
}

QString groupKey(const QString &text, const SortOptions &o)
{
    switch (o.groupBy) {
    case GroupBy::None: return {};
    case GroupBy::Prefix: return firstLetters(text.trimmed(), std::max(1, o.prefixLength));
    case GroupBy::FirstLetter: {
        const QString letter = firstLetters(text.trimmed(), 1).toUpper();
        return !letter.isEmpty() && letter[0].isDigit() ? QStringLiteral("0-9") : letter;
    }
    case GroupBy::Site: return siteOf(text);
    case GroupBy::Column: return o.separator.isEmpty() ? QString() : text.section(o.separator, o.column - 1, o.column - 1).trimmed();
    case GroupBy::Length: return QString::number(text.size());
    case GroupBy::Same: return text;
    }
    return {};
}

QString duplicateKey(const QString &text, SameWhen when)
{
    if (when == SameWhen::Exact)
        return text;
    if (when == SameWhen::SameLink) {
        const QList<Link> links = findLinks(text);
        if (!links.isEmpty())
            return canonicalLink(links.first().url);
    }
    return text.simplified().toCaseFolded();
}

class Order
{
public:
    Order(const std::vector<Item> &items, const SortOptions &o)
        : m_options(o)
        , m_collator(collator(o))
    {
        const std::size_t n = items.size();
        switch (o.orderBy) {
        case OrderBy::Original:
            break;
        case OrderBy::Alphabet: {
            // comparing by QCollatorSortKey is a little faster, but Qt 6.8 orders such keys wrongly on Windows and macOS
            m_text.reserve(n);
            for (const Item &i : items)
                m_text.push_back(i.text.trimmed());
            break;
        }
        case OrderBy::Number:
            for (const Item &i : items)
                m_value.push_back(firstNumber(i.text).value_or(missing()));
            break;
        case OrderBy::Date:
            for (const Item &i : items) {
                const auto d = firstDate(i.text);
                m_value.push_back(d ? double(*d) : missing());
            }
            break;
        case OrderBy::Length:
            for (const Item &i : items)
                m_value.push_back(double(i.text.trimmed().size()));
            break;
        case OrderBy::Random: {
            QRandomGenerator rng(o.seed);
            for (std::size_t i = 0; i < n; ++i)
                m_value.push_back(rng.generateDouble());
            break;
        }
        }
    }

    static QCollator collator(const SortOptions &o)
    {
        QLocale locale = o.locale.isEmpty() ? QLocale() : QLocale(o.locale);
        if (locale.language() == QLocale::C) // servers and scripts: "C" knows neither numbers nor letter case
            locale = QLocale(QLocale::English);
        QCollator c(locale);
        c.setNumericMode(true); // item2 before item10
        c.setCaseSensitivity(o.matchCase ? Qt::CaseSensitive : Qt::CaseInsensitive);
        return c;
    }

    void sort(std::vector<int> &rows) const
    {
        const bool down = m_options.descending;
        if (!m_text.empty()) {
            std::stable_sort(rows.begin(), rows.end(), [&](int a, int b) {
                const int c = m_collator.compare(m_text[std::size_t(a)], m_text[std::size_t(b)]);
                return down ? c > 0 : c < 0;
            });
        } else if (!m_value.empty()) {
            std::stable_sort(rows.begin(), rows.end(), [&](int a, int b) {
                const double x = m_value[std::size_t(a)], y = m_value[std::size_t(b)];
                // lines without a number or a date go last either way
                if (x == missing() || y == missing())
                    return x != missing() && y == missing();
                return down ? x > y : x < y;
            });
        } else if (down) {
            std::reverse(rows.begin(), rows.end());
        }
    }

private:
    static double missing() { return std::numeric_limits<double>::infinity(); }
    const SortOptions &m_options;
    const QCollator m_collator;
    std::vector<QString> m_text;
    std::vector<double> m_value;
};

struct Bucket
{
    QString name;
    std::vector<int> rows;
};

}

bool isGroupHeader(const QString &line)
{
    // the look is the same since version 1.0
    static const QRegularExpression re(QStringLiteral("^======= \\[(\".*\"| .+ )\\] =======$"));
    return line.startsWith("=======") && re.match(line.trimmed()).hasMatch();
}

SortResult sortLines(const QStringList &input, const SortOptions &o)
{
    SortResult result;

    // Lines of an earlier sort with headers: take the headers and the gaps
    // before them out, otherwise they would be sorted as data.
    std::vector<Item> items;
    items.reserve(std::size_t(input.size()));
    for (int i = 0; i < input.size(); ++i) {
        const QString &line = input[i];
        if (isGroupHeader(line)) {
            ++result.headersDropped;
            if (!o.dropEmpty && !items.empty() && items.back().origin == i - 1 && items.back().text.isEmpty())
                items.pop_back();
            continue;
        }
        const QString text = o.trim ? line.trimmed() : line;
        if (o.dropEmpty && line.trimmed().isEmpty()) {
            ++result.emptyDropped;
            continue;
        }
        items.push_back({text, i});
    }

    std::vector<int> rows;
    std::vector<int> extra;
    rows.reserve(items.size());
    {
        QHash<QString, int> seen;
        seen.reserve(qsizetype(items.size()));
        for (int i = 0; i < int(items.size()); ++i) {
            const QString &text = items[std::size_t(i)].text;
            if (text.trimmed().isEmpty()) {
                rows.push_back(i); // empty lines are not copies of each other
                continue;
            }
            int &count = seen[duplicateKey(text, o.sameWhen)];
            if (++count > 1) {
                ++result.duplicates;
                if (o.duplicates == Duplicates::Remove) {
                    result.removed << items[std::size_t(i)].origin;
                    continue;
                }
                if (o.duplicates == Duplicates::MoveToEnd) {
                    extra.push_back(i);
                    continue;
                }
            }
            rows.push_back(i);
        }
    }

    const Order order(items, o);

    std::vector<Bucket> buckets;
    if (o.groupBy == GroupBy::None) {
        buckets.push_back({QString(), std::move(rows)});
    } else {
        QHash<QString, int> index;
        for (const int row : rows) {
            const QString name = groupKey(items[std::size_t(row)].text, o);
            const QString key = o.matchCase ? name : name.toCaseFolded();
            auto it = index.find(key);
            if (it == index.end()) {
                it = index.insert(key, int(buckets.size()));
                buckets.push_back({name, {}});
            }
            buckets[std::size_t(*it)].rows.push_back(row);
        }
        const QCollator collator = Order::collator(o);
        const auto byName = [&](const Bucket &a, const Bucket &b) {
            if (a.name.isEmpty() != b.name.isEmpty())
                return b.name.isEmpty(); // "other" goes last
            const int c = collator.compare(a.name, b.name);
            return o.descending && o.groupOrder == GroupOrder::ByName ? c > 0 : c < 0;
        };
        if (o.groupOrder == GroupOrder::ByName)
            std::stable_sort(buckets.begin(), buckets.end(), byName);
        else if (o.groupOrder == GroupOrder::BySize)
            std::stable_sort(buckets.begin(), buckets.end(), [&](const Bucket &a, const Bucket &b) {
                return a.rows.size() != b.rows.size() ? a.rows.size() > b.rows.size() : byName(a, b);
            });
    }

    const auto emitLine = [&](const QString &text, int origin, int group) {
        result.lines << text;
        result.origin << origin;
        result.groupOf << group;
    };
    const auto emitGroup = [&](Bucket &bucket, bool isDuplicates) {
        if (bucket.rows.empty())
            return;
        order.sort(bucket.rows);
        const bool titled = o.headers && (o.groupBy != GroupBy::None || isDuplicates);
        const int group = int(result.groups.size());
        if (titled) {
            if (!result.lines.isEmpty())
                emitLine(QString(), -1, -1);
            const QString title = isDuplicates ? ' ' + o.duplicatesTitle + ' ' : bucket.name.isEmpty() ? ' ' + o.otherTitle + ' ' : '"' + bucket.name + '"';
            emitLine("======= [" + title + "] =======", -1, -1);
        }
        SortedGroup info;
        info.name = isDuplicates ? o.duplicatesTitle : bucket.name.isEmpty() && o.groupBy != GroupBy::None ? o.otherTitle : bucket.name;
        info.first = int(result.lines.size());
        info.count = int(bucket.rows.size());
        info.isDuplicates = isDuplicates;
        result.groups << info;
        for (const int row : bucket.rows)
            emitLine(items[std::size_t(row)].text, items[std::size_t(row)].origin, group);
    };
    for (Bucket &bucket : buckets)
        emitGroup(bucket, false);
    Bucket copies{QString(), std::move(extra)};
    emitGroup(copies, true);
    return result;
}

}
