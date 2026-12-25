// LoPHarp · CipherSort
#include "text/edits.h"
#include "crypto/linecipher.h"
#include "text/links.h"

#include <QRegularExpression>
#include <QSet>
#include <limits>

namespace cs {
namespace {

QString sentence(const QString &line)
{
    QString s = line.toLower();
    for (QChar &c : s) {
        if (c.isLetter()) {
            c = c.toUpper();
            break;
        }
    }
    return s;
}

QStringList found(const QString &line, Edit edit)
{
    if (edit == Edit::KeepLinks) {
        QStringList result;
        for (const Link &l : findLinks(line))
            result << l.url;
        return result;
    }
    static const QRegularExpression mail(QStringLiteral(R"([\w.+-]+@[\w-]+(?:\.[\w-]+)+)"), QRegularExpression::UseUnicodePropertiesOption);
    static const QRegularExpression phone(QStringLiteral(R"((?<![\w+])\+?\d(?:[\s().-]{0,2}\d){8,14}(?!\w))"));
    static const QRegularExpression number(QStringLiteral(R"((?<![\w.,-])-?\d+(?:[.,]\d+)?(?![\w]))"), QRegularExpression::UseUnicodePropertiesOption);
    const QRegularExpression &re = edit == Edit::KeepEmails ? mail : edit == Edit::KeepPhones ? phone : number;
    QStringList result;
    auto it = re.globalMatch(line);
    while (it.hasNext()) {
        QString text = it.next().captured();
        if (edit == Edit::KeepPhones) {
            const bool plus = text.startsWith('+');
            text.removeIf([](QChar c) { return !c.isDigit(); });
            if (plus)
                text.prepend('+');
        }
        result << text;
    }
    return result;
}

QRegularExpression compile(const SearchOptions &o)
{
    QString p = o.pattern ? o.text : QRegularExpression::escape(o.text);
    if (o.wholeWord)
        p = "(?<!\\w)(?:" + p + ")(?!\\w)";
    QRegularExpression::PatternOptions flags = QRegularExpression::UseUnicodePropertiesOption;
    if (!o.matchCase)
        flags |= QRegularExpression::CaseInsensitiveOption;
    return QRegularExpression(p, flags);
}

}

EditResult applyEdit(Edit edit, const QStringList &lines, const QString &a, const QString &b)
{
    EditResult r;
    const auto add = [&](const QString &line, int origin) {
        r.lines << line;
        r.origin << origin;
    };
    const int n = int(lines.size());

    if (edit == Edit::Reverse) {
        for (int i = n - 1; i >= 0; --i)
            add(lines[i], i);
        return r;
    }
    if (edit == Edit::JoinWith) {
        if (n)
            add(lines.join(a), 0);
        return r;
    }
    if (edit == Edit::PdfRepair) {
        // A line goes on when the text so far has no end of a sentence and the
        // next line does not start a new paragraph.
        for (int i = 0; i < n; ++i) {
            const QString line = lines[i].simplified();
            const bool goesOn = !r.lines.isEmpty() && !r.lines.last().isEmpty() && !line.isEmpty()
                && !QStringLiteral(".!?:;…").contains(r.lines.last().back());
            if (!goesOn) {
                add(line, i);
            } else if (r.lines.last().endsWith('-') && line[0].isLower()) {
                r.lines.last().chop(1);
                r.lines.last() += line;
            } else {
                r.lines.last() += ' ' + line;
            }
        }
        return r;
    }

    const int digits = int(QString::number(n).size());
    for (int i = 0; i < n; ++i) {
        const QString &line = lines[i];
        switch (edit) {
        case Edit::Trim: add(line.trimmed(), i); break;
        case Edit::CollapseSpaces: add(line.simplified(), i); break;
        case Edit::RemoveEmpty:
            if (!line.trimmed().isEmpty())
                add(line, i);
            break;
        case Edit::Lower: add(line.toLower(), i); break;
        case Edit::Upper: add(line.toUpper(), i); break;
        case Edit::Sentence: add(sentence(line), i); break;
        case Edit::Number: add(QString("%1. %2").arg(i + 1, digits).arg(line), i); break;
        case Edit::Around: add(a + line + b, i); break;
        case Edit::CutAround: {
            QString s = line;
            if (!a.isEmpty() && s.startsWith(a))
                s.remove(0, a.size());
            if (!b.isEmpty() && s.endsWith(b))
                s.chop(b.size());
            add(s, i);
            break;
        }
        case Edit::SplitBy:
            if (a.isEmpty())
                add(line, i);
            else
                for (const QString &part : line.split(a))
                    add(part.trimmed(), i);
            break;
        case Edit::KeepLinks:
        case Edit::KeepEmails:
        case Edit::KeepPhones:
        case Edit::KeepNumbers:
            for (const QString &f : found(line, edit))
                add(f, i);
            break;
        case Edit::CleanLinks: {
            QString s = line;
            const QList<Link> links = findLinks(line);
            for (auto it = links.crbegin(); it != links.crend(); ++it) {
                const QString clean = withoutTracking(it->url);
                if (clean != it->url)
                    s.replace(it->start, it->length, clean);
            }
            add(s, i);
            break;
        }
        case Edit::Reverse:
        case Edit::JoinWith:
        case Edit::PdfRepair: break;
        }
    }
    return r;
}

QList<Match> findAll(const QStringList &lines, const SearchOptions &o, QString *error, int limit)
{
    QList<Match> result;
    if (error)
        error->clear();
    if (o.text.isEmpty())
        return result;
    const QRegularExpression re = compile(o);
    if (!re.isValid()) {
        if (error)
            *error = re.errorString();
        return result;
    }
    for (int i = 0; i < lines.size(); ++i) {
        auto it = re.globalMatch(lines[i]);
        while (it.hasNext()) {
            const auto m = it.next();
            if (m.capturedLength() == 0)
                continue;
            result << Match{i, int(m.capturedStart()), int(m.capturedLength())};
            if (result.size() >= limit)
                return result;
        }
    }
    return result;
}

QStringList replaceAll(const QStringList &lines, const SearchOptions &o, const QString &with, int *count)
{
    *count = int(findAll(lines, o, nullptr, std::numeric_limits<int>::max()).size());
    if (*count == 0)
        return lines;
    const QRegularExpression re = compile(o);
    // \1 means a captured part, and plain searches capture nothing
    QStringList result = lines;
    for (QString &line : result)
        line.replace(re, with);
    return result;
}

ListStats statsOf(const QStringList &lines)
{
    ListStats s;
    QSet<QString> seen;
    seen.reserve(lines.size());
    s.lines = int(lines.size());
    for (const QString &line : lines) {
        s.characters += line.size();
        if (line.trimmed().isEmpty()) {
            ++s.empty;
            continue;
        }
        seen.insert(line);
        if (isHiddenLine(line))
            ++s.hidden;
        else if (!findLinks(line).isEmpty())
            ++s.links;
    }
    s.unique = int(seen.size());
    return s;
}

}
