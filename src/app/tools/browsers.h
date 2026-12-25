// LoPHarp · CipherSort
#pragma once
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

struct Browser
{
    QString name;
    QString program;
    QString privateFlag;
};

// Browsers that are really installed, best known first.
QList<Browser> installedBrowsers();

// A link that may be handed to another program: http(s) with a host, nothing else.
bool isSafeLink(const QUrl &url);

bool openInBrowser(const Browser &browser, const QUrl &url, bool privately);
