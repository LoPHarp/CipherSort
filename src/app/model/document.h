// LoPHarp · CipherSort
#pragma once
#include <QtQml/qqmlregistration.h>
#include "crypto/container.h"
#include "model/history.h"
#include "model/linemodel.h"
#include "sort/sorter.h"
#include "text/textfile.h"

#include <QDateTime>
#include <QObject>
#include <QVariantList>
#include <atomic>
#include <memory>

// One open file. The file on disk changes only in save() and protect().
class Document : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    Q_PROPERTY(QString title READ title NOTIFY pathChanged)
    Q_PROPERTY(int untitledNumber READ untitledNumber NOTIFY pathChanged)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool modified READ isModified NOTIFY historyChanged)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(LineModel *lines READ model CONSTANT)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(QVariantList steps READ steps NOTIFY historyChanged)
    Q_PROPERTY(int position READ position NOTIFY historyChanged)
    Q_PROPERTY(QString encoding READ encoding WRITE setEncoding NOTIFY formatChanged)
    Q_PROPERTY(QString lineEnd READ lineEnd WRITE setLineEnd NOTIFY formatChanged)
    Q_PROPERTY(bool needsKeyFile READ needsKeyFile NOTIFY stateChanged)
    Q_PROPERTY(bool usesKeyFile READ usesKeyFile NOTIFY stateChanged)
    Q_PROPERTY(bool oldFormat READ isOldFormat NOTIFY stateChanged)
    Q_PROPERTY(int keyMemory READ keyMemory NOTIFY stateChanged)
    Q_PROPERTY(qint64 fileSize READ fileSize NOTIFY stateChanged)
public:
    // Plain: ordinary text. Locked: encrypted, only bytes to see.
    // Unlocked: encrypted on disk, open here; saving encrypts again.
    enum State { Plain, Locked, Unlocked };
    Q_ENUM(State)
    enum Problem {
        NoProblem, CannotRead, CannotWrite, IsBinary, WrongPassword, NeedsKeyFile, KeyFileUnreadable, Damaged, Truncated,
        NewerVersion, UnsafeParameters, OutOfMemory, EmptyPassword, NotText, ChangedOutside, LettersLost, NothingHidden, Cancelled,
        NotOldFormat, NoPath,
        WouldExpose // an old encrypted file is about to be saved as open text
    };
    Q_ENUM(Problem)

    explicit Document(QObject *parent = nullptr);
    ~Document() override;

    // -- file
    Problem load(const QString &path);
    void newFile(const QStringList &lines = {});
    Q_INVOKABLE void save(bool force = false);
    Q_INVOKABLE void saveAs(const QString &path);
    Q_INVOKABLE void reopenAs(const QString &encoding);

    // -- protection; password fields are wiped by the caller
    Q_INVOKABLE void protect(const QString &password, const QString &keyFile, int level, const QString &target, bool removeOriginal);
    Q_INVOKABLE void unlock(const QString &password, const QString &keyFile);
    Q_INVOKABLE void openOldFormat(const QString &password);
    Q_INVOKABLE void lock();
    Q_INVOKABLE void unprotect(); // the file itself becomes open text again
    Q_INVOKABLE QString unprotectedPath() const;
    Q_INVOKABLE void saveOpenCopy(const QString &path); // decrypted, the user asked for it
    Q_INVOKABLE void hideSelected(const QString &password);
    Q_INVOKABLE void revealHidden(const QString &password);
    Q_INVOKABLE QString protectedPath() const;
    Q_INVOKABLE void cancel();

    // -- editing
    Q_INVOKABLE void setLine(int line, const QString &text);
    Q_INVOKABLE void splitLine(int line, int position);
    Q_INVOKABLE void joinWithPrevious(int line);
    Q_INVOKABLE int insertText(int line, const QString &text); // before the line, returns the count
    Q_INVOKABLE void removeSelected();
    Q_INVOKABLE void moveSelected(int by);
    Q_INVOKABLE QString selectedText() const;
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void goTo(int step);

    void applySort(const cs::SortResult &result, bool onlySelected);
    void applyEdit(const cs::EditResult &result, bool onlySelected);
    int applyReplace(const cs::SearchOptions &options, const QString &with);

    const QStringList &lines() const { return m_lines; }
    QStringList linesOrSelected(bool onlySelected) const;
    QByteArray bytes() const;

    QString path() const { return m_path; }
    QString title() const;
    int untitledNumber() const { return m_untitled; }
    void setUntitledNumber(int n) { m_untitled = n; emit pathChanged(); }
    State state() const { return m_state; }
    bool isModified() const { return m_state != Locked && !m_history.isSaved(); }
    bool isBusy() const { return m_busy; }
    LineModel *model() { return &m_model; }
    bool canUndo() const { return m_state != Locked && m_history.canUndo(); }
    bool canRedo() const { return m_state != Locked && m_history.canRedo(); }
    QVariantList steps() const;
    int position() const { return m_history.position(); }
    QString encoding() const { return m_format.encoding; }
    void setEncoding(const QString &encoding);
    QString lineEnd() const { return cs::lineEndName(m_format.lineEnd); }
    void setLineEnd(const QString &name);
    bool needsKeyFile() const { return m_state == Locked && m_header.usesKeyFile; }
    bool usesKeyFile() const { return m_state == Unlocked ? m_key.usesKeyFile() : m_header.usesKeyFile; }
    bool isOldFormat() const { return m_state == Locked && m_oldFormat; }
    int keyMemory() const { return int(m_header.params.memoryKiB / 1024); }
    qint64 fileSize() const { return m_diskSize; }

    static Problem problemOf(cs::CryptoError error);

signals:
    void pathChanged();
    void stateChanged();
    void historyChanged();
    void busyChanged();
    void formatChanged();
    void textChanged(); // anything that changes counts or previews
    void failed(int problem);
    void saved();
    void locked();       // after protect() and lock()
    void unlocked();
    void originalKept(const QString &path);
    void originalRemoved();
    void decrypted();
    void oldFormatOpened(int leakedCharacters);
    void editPlaced(int line, int cursor); // where the caret goes after split or join
    void cipherReady(const QByteArray &before, const QByteArray &after);

private:
    struct JobResult;
    template<typename Work, typename Done>
    void run(Work work, Done done);
    void setBusy(bool busy);
    void setState(State state);
    void showAll(const QList<int> &origin = {}, const QList<int> &groups = {});
    void push(History::Kind kind, int count, int at, const QStringList &before, const QStringList &after);
    void pushWhole(History::Kind kind, int count, const QStringList &after, const QList<int> &origin = {}, const QList<int> &groups = {});
    void replaceSelection(History::Kind kind, const QStringList &with, const QList<int> &origin, const QList<int> &groups);
    void rememberDisk();
    bool changedOutside() const;
    Problem loadBytes(const QByteArray &bytes);
    void enterLocked(const QByteArray &cipher);
    void wipeText();
    cs::Metadata metadata() const;

    QString m_path;
    int m_untitled = 1;
    State m_state = Plain;
    bool m_busy = false;
    bool m_oldFormat = false;
    bool m_wasEncrypted = false;
    cs::TextFormat m_format;
    QStringList m_lines;
    LineModel m_model;
    History m_history;
    cs::FileKey m_key;
    cs::ContainerHeader m_header;
    QDateTime m_diskTime;
    qint64 m_diskSize = 0;
    std::shared_ptr<std::atomic_bool> m_cancel;
};
