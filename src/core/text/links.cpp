// LoPHarp · CipherSort
#include "text/links.h"

#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

namespace cs {
namespace {

const QRegularExpression &linkPattern()
{
    static const QRegularExpression re(
        QStringLiteral(R"((?<![\w@./-])(?:https?://|www\.|(?:[a-z0-9](?:[a-z0-9-]*[a-z0-9])?\.)+)"
                       R"((?:com|net|org|io|dev|me|app|ai|co|info|biz|shop|store|site|online|tech|cloud|gg|tv|eu|uk|de|fr|it|es|pl|cz|gr|cy|ru|ua|by|kz|us|ca|xyz|рф|укр)(?=[/:?#\s,;)\]]|$))[^\s<>"'`|]*)"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    return re;
}

bool isYouTube(const QUrl &url)
{
    const QString host = url.host().toLower();
    return host == "youtu.be" || host == "youtube.com" || host.endsWith(".youtube.com");
}

bool isTracking(const QString &name, const QUrl &url)
{
    static const QStringList exact = {"fbclid", "gclid", "yclid", "igshid", "igsh", "mc_cid", "mc_eid", "_ga", "ref_src", "si"};
    return name.startsWith("utm_", Qt::CaseInsensitive) || exact.contains(name.toLower())
        || (name == "feature" && isYouTube(url));
}

QString bareHost(const QUrl &url)
{
    QString host = url.host().toLower();
    if (host.startsWith("www."))
        host.remove(0, 4);
    return host;
}

QUrl cleaned(const QString &text)
{
    QUrl url(text);
    if (url.hasQuery()) {
        const QUrlQuery before(url);
        QUrlQuery after;
        for (const auto &[name, value] : before.queryItems(QUrl::FullyEncoded))
            if (!isTracking(name, url))
                after.addQueryItem(name, value);
        url.setQuery(after);
        if (after.isEmpty())
            url.setQuery(QString());
    }
    return url;
}

}

QList<Link> findLinks(const QString &line)
{
    QList<Link> result;
    if (!line.contains('.') && !line.contains("://"))
        return result;
    auto it = linkPattern().globalMatch(line);
    while (it.hasNext()) {
        const auto m = it.next();
        QString text = m.captured();
        // punctuation of the sentence around the link is not part of it
        while (!text.isEmpty()) {
            const QChar last = text.back();
            const bool unpairedBracket = (last == ')' && text.count('(') < text.count(')')) || (last == ']' && text.count('[') < text.count(']'));
            if (!QStringLiteral(".,;:!?»”}").contains(last) && !unpairedBracket)
                break;
            text.chop(1);
        }
        const bool hasScheme = text.startsWith("http://", Qt::CaseInsensitive) || text.startsWith("https://", Qt::CaseInsensitive);
        const QUrl url(hasScheme ? text : "https://" + text, QUrl::TolerantMode);
        if (!url.isValid() || url.host().isEmpty() || (hasScheme ? false : !url.host().contains('.')))
            continue;
        result << Link{int(m.capturedStart()), int(text.size()), url.toString(QUrl::FullyEncoded), bareHost(url)};
    }
    return result;
}

QString siteOf(const QString &line)
{
    const QList<Link> links = findLinks(line);
    return links.isEmpty() ? QString() : links.first().site;
}

QString canonicalLink(const QString &text)
{
    const QUrl url = cleaned(text);
    QString path = url.path(QUrl::FullyEncoded);
    if (isYouTube(url)) {
        // the short, the mobile and the full address of one video
        const QString video = url.host().toLower() == "youtu.be" ? path.section('/', 1, 1) : QUrlQuery(url).queryItemValue("v");
        if (!video.isEmpty())
            return "youtube.com/watch?v=" + video;
    }
    while (path.endsWith('/'))
        path.chop(1);
    QString result = bareHost(url);
    if (url.port() != -1 && url.port() != 80 && url.port() != 443)
        result += ':' + QString::number(url.port());
    result += path;
    if (url.hasQuery())
        result += '?' + url.query(QUrl::FullyEncoded);
    return result;
}

QString withoutTracking(const QString &url)
{
    return cleaned(url).toString(QUrl::FullyEncoded);
}

}
