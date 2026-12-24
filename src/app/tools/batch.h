#pragma once
#include <QtQml/qqmlregistration.h>
#include <QAbstractListModel>
#include <QList>
#include <QUrl>
#include <atomic>
#include <memory>

// Many files of any kind at once. Works through them one by one in the
// background; every result is written next to its source.
class Batch : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(bool running READ isRunning NOTIFY changed)
    Q_PROPERTY(int done READ done NOTIFY changed)
    Q_PROPERTY(int failures READ failures NOTIFY changed)
    Q_PROPERTY(int encryptable READ encryptable NOTIFY changed)
    Q_PROPERTY(int decryptable READ decryptable NOTIFY changed)
    Q_PROPERTY(qint64 totalSize READ totalSize NOTIFY changed)
public:
    enum Role { NameRole = Qt::UserRole + 1, FolderRole, SizeRole, EncryptedRole, StateRole, ProgressRole, ProblemRole, ResultRole };
    enum State { Waiting, Working, Finished, Failed, Skipped };
    Q_ENUM(State)

    explicit Batch(QObject *parent = nullptr);
    ~Batch() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void addUrls(const QList<QUrl> &urls);
    void addPaths(const QStringList &paths);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void encrypt(const QString &password, const QString &keyFile, int level, bool removeOriginals);
    Q_INVOKABLE void decrypt(const QString &password, const QString &keyFile, bool removeOriginals);
    Q_INVOKABLE void cancel();

    int count() const { return int(m_items.size()); }
    bool isRunning() const { return m_running; }
    int done() const;
    int failures() const;
    int encryptable() const;
    int decryptable() const;
    qint64 totalSize() const;

signals:
    void changed();
    void finished(int done, int failed);

private:
    struct Item
    {
        QString path;
        qint64 size = 0;
        bool encrypted = false;
        State state = Waiting;
        double progress = 0;
        int problem = 0; // Document::Problem
        QString result;
    };
    void start(bool encrypting, const QString &password, const QString &keyFile, int level, bool removeOriginals);
    void update(const QString &path, State state, double progress, int problem = 0, const QString &result = {});

    QList<Item> m_items;
    bool m_running = false;
    std::shared_ptr<std::atomic_bool> m_cancel;
};

// "report.pdf" -> "report (2).pdf" while the name is taken
QString freeName(const QString &path);
// The name comes from inside a file, so it must not lead out of the folder
QString safeFileName(const QString &name);
