// LoPHarp · CipherSort
#include "sort/keys.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QTimeZone>

namespace cs {

std::optional<double> firstNumber(const QString &line)
{
    static const QRegularExpression re(QStringLiteral(
        "(?<![\\p{L}\\p{N}])[-\\x{2212}]?\\d{1,3}(?:[ \\x{00A0}\\x{202F}]\\d{3})+(?!\\d)(?:[.,]\\d+)?|(?:(?<![\\p{L}\\p{N}])[-\\x{2212}])?\\d+(?:[.,]\\d+)*"));
    const auto m = re.match(line);
    if (!m.hasMatch())
        return {};
    QString s = m.captured();
    s.removeIf([](QChar c) { return c.isSpace(); });
    s.replace(QChar(0x2212), '-');
    s.replace(',', '.');
    // several points mean thousands ("1.250.000"), one means a fraction
    if (s.count('.') > 1)
        s.remove('.');
    bool ok = false;
    const double value = s.toDouble(&ok);
    return ok ? std::optional<double>(value) : std::nullopt;
}

std::optional<qint64> firstDate(const QString &line)
{
    static const QRegularExpression re(QStringLiteral(
        "(?<!\\d)(?:(\\d{4})[-./](\\d{1,2})[-./](\\d{1,2})|(\\d{1,2})[-./](\\d{1,2})[-./](\\d{4}|\\d{2}))(?!\\d)"
        "(?:[ T,]+(\\d{1,2}):(\\d{2})(?::(\\d{2}))?)?"));
    auto it = re.globalMatch(line);
    while (it.hasNext()) {
        const auto m = it.next();
        int y, mon, d;
        if (!m.captured(1).isEmpty()) {
            y = m.captured(1).toInt();
            mon = m.captured(2).toInt();
            d = m.captured(3).toInt();
        } else {
            d = m.captured(4).toInt();
            mon = m.captured(5).toInt();
            y = m.captured(6).toInt();
            if (y < 100)
                y += y < 70 ? 2000 : 1900;
        }
        const QDate date(y, mon, d);
        if (!date.isValid())
            continue;
        QTime time(0, 0);
        if (!m.captured(7).isEmpty())
            time = QTime(m.captured(7).toInt(), m.captured(8).toInt(), m.captured(9).toInt());
        return QDateTime(date, time.isValid() ? time : QTime(0, 0), QTimeZone::UTC).toSecsSinceEpoch();
    }
    return {};
}

}
