// LoPHarp · CipherSort
#pragma once
#include <QtQml/qqmlregistration.h>
#include "tools/browsers.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>

class Document;

// Links in the document: which sites, how many, and opening them in bulk.
class LinkTool : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(QVariantList sites READ sites NOTIFY sitesChanged)
    Q_PROPERTY(int total READ total NOTIFY sitesChanged)
    Q_PROPERTY(int selected READ selected NOTIFY selectionChanged)
    Q_PROPERTY(QStringList browsers READ browserNames CONSTANT)
    Q_PROPERTY(int browser READ browser WRITE setBrowser NOTIFY settingsChanged)
    Q_PROPERTY(bool privately READ isPrivate WRITE setPrivate NOTIFY settingsChanged)
    Q_PROPERTY(int pause READ pause WRITE setPause NOTIFY settingsChanged)
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY settingsChanged)
    Q_PROPERTY(int opening READ opening NOTIFY openingChanged)
    Q_PROPERTY(int openingTotal READ openingTotal NOTIFY openingChanged)
public:
    explicit LinkTool(QObject *parent = nullptr);
    void setDocument(Document *document);

    Q_INVOKABLE void selectSite(const QString &site);
    Q_INVOKABLE void openSelected();
    Q_INVOKABLE void openLine(int line);
    Q_INVOKABLE void stop();
    Q_INVOKABLE QString selectedLinks() const; // one per line, for the clipboard

    QVariantList sites() const { return m_sites; }
    int total() const { return m_total; }
    int selected() const { return m_selected; }
    QStringList browserNames() const;
    int browser() const { return m_browser; } // -1 is the system one
    void setBrowser(int index);
    bool isPrivate() const { return m_private; }
    void setPrivate(bool on);
    int pause() const { return m_pause; }
    void setPause(int ms);
    bool isActive() const { return m_active; }
    void setActive(bool active);
    int opening() const { return int(m_opened); }
    int openingTotal() const { return int(m_queue.size()); }

signals:
    void sitesChanged();
    void selectionChanged();
    void settingsChanged();
    void openingChanged();
    void opened(int count);
    void openFailed();

private:
    void recount();
    void recountSelection();
    QStringList linksOf(const QList<int> &lines) const;
    void openNext();

    QPointer<Document> m_document;
    QList<Browser> m_browsers;
    QVariantList m_sites;
    int m_total = 0, m_selected = 0, m_browser = -1, m_pause = 150;
    bool m_private = false, m_active = false;
    QTimer m_delay, m_selectionDelay, m_opener;
    QStringList m_queue;
    int m_opened = 0;
};
