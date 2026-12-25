// LoPHarp · CipherSort
#pragma once
#include "model/document.h"
#include "model/filetree.h"
#include "tools/batch.h"
#include "tools/ciphertool.h"
#include "tools/linktool.h"
#include "tools/searchtool.h"
#include "tools/sorttool.h"
#include "translator.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QUrl>

// Ties everything together: open documents, tools, settings, auto-lock.
// QML sees it as `app`.
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject *> documents READ documentObjects NOTIFY documentsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentChanged)
    Q_PROPERTY(Document *doc READ current NOTIFY currentChanged)
    Q_PROPERTY(FileTree *files READ files CONSTANT)
    Q_PROPERTY(SortTool *sorting READ sorting CONSTANT)
    Q_PROPERTY(SearchTool *search READ search CONSTANT)
    Q_PROPERTY(LinkTool *links READ links CONSTANT)
    Q_PROPERTY(CipherTool *cipher READ cipher CONSTANT)
    Q_PROPERTY(Batch *batch READ batch CONSTANT)
    Q_PROPERTY(QStringList recent READ recent NOTIFY recentChanged)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged)
    Q_PROPERTY(QStringList encodings READ encodings CONSTANT)

    Q_PROPERTY(bool animations READ animations WRITE setAnimations NOTIFY settingsChanged)
    Q_PROPERTY(int autoLock READ autoLock WRITE setAutoLock NOTIFY settingsChanged) // minutes, 0 = never
    Q_PROPERTY(int fontSize READ fontSize WRITE setFontSize NOTIFY settingsChanged)
    Q_PROPERTY(qreal zoom READ zoom WRITE setZoom NOTIFY settingsChanged) // of the whole interface
    Q_PROPERTY(int level READ level WRITE setLevel NOTIFY settingsChanged)
    Q_PROPERTY(bool showFiles READ showFiles WRITE setShowFiles NOTIFY settingsChanged)
    Q_PROPERTY(QString version READ version CONSTANT)
public:
    explicit AppController(Translator *translator, QObject *parent = nullptr);

    Q_INVOKABLE void open(const QString &path);
    Q_INVOKABLE void openUrl(const QUrl &url);
    Q_INVOKABLE void openUrls(const QList<QUrl> &urls);
    Q_INVOKABLE void newDocument();
    Q_INVOKABLE void close(int index);
    Q_INVOKABLE bool hasUnsaved() const;
    Q_INVOKABLE void restoreSession();
    Q_INVOKABLE void saveSession();

    Q_INVOKABLE void copy(const QString &text);
    Q_INVOKABLE void cut();
    Q_INVOKABLE void paste(int line);
    Q_INVOKABLE void edit(const QString &name, const QString &a = {}, const QString &b = {}, bool onlySelected = false);
    Q_INVOKABLE void lockCurrent();
    Q_INVOKABLE void lockAll();
    Q_INVOKABLE void showInFolder(const QString &path);
    Q_INVOKABLE QString toPath(const QUrl &url) const { return url.toLocalFile(); }
    Q_INVOKABLE QString shortPath(const QString &path) const; // the home folder is "~"
    Q_INVOKABLE QUrl toUrl(const QString &path) const { return QUrl::fromLocalFile(path); }
    Q_INVOKABLE bool exists(const QString &path) const;
    Q_INVOKABLE void copyArmored();
    Q_INVOKABLE void activity() { m_idle.restart(); }

    QList<QObject *> documentObjects() const;
    int currentIndex() const { return m_current; }
    void setCurrentIndex(int index);
    Document *current() const { return m_current >= 0 && m_current < m_documents.size() ? m_documents[m_current] : nullptr; }
    FileTree *files() { return &m_files; }
    SortTool *sorting() { return &m_sorting; }
    SearchTool *search() { return &m_search; }
    LinkTool *links() { return &m_links; }
    CipherTool *cipher() { return &m_cipher; }
    Batch *batch() { return &m_batch; }
    QStringList recent() const { return m_recent; }
    QVariantMap stats() const { return m_stats; }
    QStringList encodings() const { return cs::encodings(); }
    QString version() const;

    bool animations() const { return m_animations; }
    void setAnimations(bool on);
    int autoLock() const { return m_autoLock; }
    void setAutoLock(int minutes);
    int fontSize() const { return m_fontSize; }
    void setFontSize(int size);
    qreal zoom() const { return m_zoom; }
    void setZoom(qreal zoom);
    int level() const { return m_level; }
    void setLevel(int level);
    bool showFiles() const { return m_showFiles; }
    void setShowFiles(bool on);

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void documentsChanged();
    void currentChanged();
    void recentChanged();
    void statsChanged();
    void settingsChanged();
    void toast(const QString &kind, const QString &text); // "good", "info", "bad"
    void problem(int problem);                            // needs an answer from the user
    void autoLocked();
    void binaryAdded(); // not text: it went to the list of many files

private:
    Document *add();
    void bind();
    void remember(const QString &path);
    void updateStats();
    void checkIdle();
    void saveAndLock(Document *document);
    void say(const char *kind, const QString &key, const QVariant &a = QVariant(), const QVariant &b = QVariant());

    Translator *m_t;
    QList<Document *> m_documents;
    int m_current = -1;
    int m_untitled = 0;
    FileTree m_files;
    SortTool m_sorting;
    SearchTool m_search;
    LinkTool m_links;
    CipherTool m_cipher;
    Batch m_batch;
    QStringList m_recent;
    QVariantMap m_stats;
    QTimer m_statsDelay, m_idleCheck;
    QElapsedTimer m_idle;
    bool m_animations = true, m_showFiles = true;
    qreal m_zoom = 1.2;
    int m_autoLock = 5, m_fontSize = 14, m_level = 1;
};
