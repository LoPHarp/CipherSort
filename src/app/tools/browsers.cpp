// LoPHarp · CipherSort
#include "tools/browsers.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace {

struct Known
{
    const char *name;
    const char *privateFlag;
    QStringList commands; // Linux and PATH everywhere
    QStringList windows;  // below Program Files or LocalAppData
    const char *mac;
};

const QList<Known> &known()
{
    static const QList<Known> list = {
        {"Brave", "--incognito", {"brave", "brave-browser", "com.brave.Browser"}, {"BraveSoftware/Brave-Browser/Application/brave.exe"}, "Brave Browser"},
        {"Chrome", "--incognito", {"google-chrome", "google-chrome-stable", "chrome", "com.google.Chrome"}, {"Google/Chrome/Application/chrome.exe"}, "Google Chrome"},
        {"Chromium", "--incognito", {"chromium", "chromium-browser", "org.chromium.Chromium"}, {"Chromium/Application/chrome.exe"}, "Chromium"},
        {"Firefox", "--private-window", {"firefox", "org.mozilla.firefox"}, {"Mozilla Firefox/firefox.exe"}, "Firefox"},
        {"LibreWolf", "--private-window", {"librewolf", "io.gitlab.librewolf-community"}, {"LibreWolf/librewolf.exe"}, "LibreWolf"},
        {"Vivaldi", "--incognito", {"vivaldi", "vivaldi-stable", "com.vivaldi.Vivaldi"}, {"Vivaldi/Application/vivaldi.exe"}, "Vivaldi"},
        {"Opera", "--private", {"opera", "com.opera.Opera"}, {"Programs/Opera/opera.exe", "Programs/Opera/launcher.exe"}, "Opera"},
        {"Opera GX", "--private", {"opera-gx"}, {"Programs/Opera GX/opera.exe", "Programs/Opera GX/launcher.exe"}, "Opera GX"},
        {"Edge", "--inprivate", {"microsoft-edge", "microsoft-edge-stable", "com.microsoft.Edge"}, {"Microsoft/Edge/Application/msedge.exe"}, "Microsoft Edge"},
    };
    return list;
}

QString locate(const Known &k)
{
#if defined(Q_OS_WIN)
    const QStringList roots = {qEnvironmentVariable("PROGRAMW6432"), qEnvironmentVariable("PROGRAMFILES"),
                               qEnvironmentVariable("PROGRAMFILES(X86)"), qEnvironmentVariable("LOCALAPPDATA")};
    for (const QString &root : roots)
        for (const QString &tail : k.windows)
            if (!root.isEmpty() && QFileInfo::exists(root + '/' + tail))
                return root + '/' + tail;
#elif defined(Q_OS_MACOS)
    const QString app = QStringLiteral("/Applications/%1.app/Contents/MacOS/%1").arg(QLatin1String(k.mac));
    if (QFileInfo::exists(app))
        return app;
#endif
    const QStringList flatpak = {"/var/lib/flatpak/exports/bin", QDir::homePath() + "/.local/share/flatpak/exports/bin"};
    for (const QString &command : k.commands) {
        QString found = QStandardPaths::findExecutable(command);
        if (found.isEmpty())
            found = QStandardPaths::findExecutable(command, flatpak);
        if (!found.isEmpty())
            return found;
    }
    return {};
}

}

QList<Browser> installedBrowsers()
{
    QList<Browser> result;
    for (const Known &k : known()) {
        const QString program = locate(k);
        if (!program.isEmpty())
            result << Browser{QLatin1String(k.name), program, QLatin1String(k.privateFlag)};
    }
    return result;
}

bool isSafeLink(const QUrl &url)
{
    return url.isValid() && (url.scheme() == "http" || url.scheme() == "https") && !url.host().isEmpty();
}

bool openInBrowser(const Browser &browser, const QUrl &url, bool privately)
{
    if (!isSafeLink(url))
        return false;
    QStringList arguments;
    if (privately)
        arguments << browser.privateFlag;
    arguments << url.toString(QUrl::FullyEncoded);
    return QProcess::startDetached(browser.program, arguments);
}
