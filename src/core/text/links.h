// LoPHarp · CipherSort
#pragma once
#include <QList>
#include <QString>

namespace cs {

struct Link
{
    int start = 0;
    int length = 0;
    QString url;  // ready to open: always http or https
    QString site; // "github.com", lower case, without www
};

QList<Link> findLinks(const QString &line);

// The site of the first link in the line, empty when there is none.
QString siteOf(const QString &line);

// The same page written in different ways gives the same text: scheme, www,
// letter case of the site, last slash, #part and tracking tags do not count.
QString canonicalLink(const QString &url);

// The address without utm_... and similar tags.
QString withoutTracking(const QString &url);

}
