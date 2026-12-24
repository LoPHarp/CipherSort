#include "tools/batch.h"
#include "crypto/container.h"
#include "model/document.h"

#include <QDirIterator>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QPointer>
#include <QSaveFile>
#include <QtConcurrent>

QString freeName(const QString &path)
{
    if (!QFileInfo::exists(path))
        return path;
    const QFileInfo info(path);
    const QString suffix = info.suffix().isEmpty() ? QString() : '.' + info.suffix();
    for (int i = 2;; ++i) {
        const QString next = QStringLiteral("%1/%2 (%3)%4").arg(info.absolutePath(), info.completeBaseName()).arg(i).arg(suffix);
        if (!QFileInfo::exists(next))
            return next;
    }
}

QString safeFileName(const QString &name)
{
    QString safe = name.section('/', -1).section('\\', -1);
    safe.removeIf([](QChar c) { return c.unicode() < 0x20 || QStringLiteral("<>:\"|?*").contains(c); });
    while (safe.startsWith('.') || safe.startsWith(' '))
        safe.remove(0, 1);
    return safe.left(200);
}

Batch::Batch(QObject *parent)
    : QAbstractListModel(parent)
{
}

Batch::~Batch()
{
    cancel();
}

int Batch::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QHash<int, QByteArray> Batch::roleNames() const
{
    return {{NameRole, "name"}, {FolderRole, "folder"}, {SizeRole, "size"}, {EncryptedRole, "encrypted"},
            {StateRole, "itemState"}, {ProgressRole, "progress"}, {ProblemRole, "problem"}, {ResultRole, "result"}};
}

QVariant Batch::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_items.size())
        return {};
    const Item &i = m_items[index.row()];
    switch (role) {
    case NameRole: return QFileInfo(i.path).fileName();
    case FolderRole: return QFileInfo(i.path).absolutePath();
    case SizeRole: return i.size;
    case EncryptedRole: return i.encrypted;
    case StateRole: return i.state;
    case ProgressRole: return i.progress;
    case ProblemRole: return i.problem;
    case ResultRole: return QFileInfo(i.result).fileName();
    }
    return {};
}

void Batch::addUrls(const QList<QUrl> &urls)
{
    QStringList paths;
    for (const QUrl &url : urls)
        if (url.isLocalFile())
            paths << url.toLocalFile();
    addPaths(paths);
}

void Batch::addPaths(const QStringList &paths)
{
    if (m_running)
        return;
    QStringList files;
    for (const QString &path : paths) {
        if (QFileInfo(path).isDir()) {
            QDirIterator it(path, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
            while (it.hasNext() && files.size() < 20000)
                files << it.next();
        } else if (QFileInfo(path).isFile()) {
            files << QFileInfo(path).absoluteFilePath();
        }
    }
    files.removeIf([this](const QString &f) {
        return std::any_of(m_items.cbegin(), m_items.cend(), [&](const Item &i) { return i.path == f; });
    });
    files.removeDuplicates();
    if (files.isEmpty())
        return;
    beginInsertRows({}, int(m_items.size()), int(m_items.size() + files.size()) - 1);
    for (const QString &path : files) {
        Item item;
        item.path = path;
        item.size = QFileInfo(path).size();
        QFile file(path);
        item.encrypted = file.open(QIODevice::ReadOnly) && cs::looksEncrypted(file.read(16));
        m_items << item;
    }
    endInsertRows();
    emit changed();
}

void Batch::remove(int row)
{
    if (m_running || row < 0 || row >= m_items.size())
        return;
    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit changed();
}

void Batch::clear()
{
    if (m_running)
        return;
    beginResetModel();
    m_items.clear();
    endResetModel();
    emit changed();
}

void Batch::cancel()
{
    if (m_cancel)
        *m_cancel = true;
}

void Batch::encrypt(const QString &password, const QString &keyFile, int level, bool removeOriginals)
{
    start(true, password, keyFile, level, removeOriginals);
}

void Batch::decrypt(const QString &password, const QString &keyFile, bool removeOriginals)
{
    start(false, password, keyFile, 0, removeOriginals);
}

void Batch::update(const QString &path, State state, double progress, int problem, const QString &result)
{
    for (int row = 0; row < m_items.size(); ++row) {
        Item &i = m_items[row];
        if (i.path != path)
            continue;
        const bool stateChanged = i.state != state;
        i.state = state;
        i.progress = progress;
        i.problem = problem;
        i.result = result;
        emit dataChanged(index(row), index(row), {StateRole, ProgressRole, ProblemRole, ResultRole});
        if (stateChanged)
            emit changed();
        return;
    }
}

void Batch::start(bool encrypting, const QString &password, const QString &keyFile, int level, bool removeOriginals)
{
    if (m_running)
        return;
    QStringList paths;
    for (Item &i : m_items) {
        if (i.state == Finished)
            continue;
        i.state = i.encrypted != encrypting ? Waiting : Skipped;
        i.problem = 0;
        i.progress = 0;
        if (i.state == Waiting)
            paths << i.path;
    }
    if (!m_items.isEmpty())
        emit dataChanged(index(0), index(count() - 1));
    if (paths.isEmpty())
        return;
    m_running = true;
    emit changed();
    m_cancel = std::make_shared<std::atomic_bool>(false);

    const QPointer<Batch> self(this);
    const auto cancelled = m_cancel;
    const auto report = [self](const QString &path, State state, double progress, int problem = 0, const QString &result = {}) {
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), [=] { if (self) self->update(path, state, progress, problem, result); }, Qt::QueuedConnection);
    };

    auto future = QtConcurrent::run([=] {
        QByteArray digest;
        if (!keyFile.isEmpty()) {
            QFile file(keyFile);
            if (!file.open(QIODevice::ReadOnly) || cs::keyFileDigest(file, &digest) != cs::CryptoError::None) {
                for (const QString &path : paths)
                    report(path, Failed, 0, Document::KeyFileUnreadable);
                return;
            }
        }
        // One key for the whole batch: the salt is shared, the stream header of
        // every file is its own, so no two files share a key stream.
        cs::FileKey key;
        if (encrypting) {
            const cs::KdfParams params = level <= 0 ? cs::KdfParams::fast() : level == 1 ? cs::KdfParams::strong() : cs::KdfParams::maximum();
            const cs::CryptoError e = cs::FileKey::create(password, digest, params, &key);
            if (e != cs::CryptoError::None) {
                for (const QString &path : paths)
                    report(path, Failed, 0, Document::problemOf(e));
                return;
            }
        }
        for (const QString &path : paths) {
            if (*cancelled) {
                report(path, Skipped, 0, Document::Cancelled);
                continue;
            }
            report(path, Working, 0);
            QFile in(path);
            if (!in.open(QIODevice::ReadOnly)) {
                report(path, Failed, 0, Document::CannotRead);
                continue;
            }
            QElapsedTimer clock;
            clock.start();
            const cs::Progress progress = [&](qint64 done, qint64 total) {
                if (clock.elapsed() > 40) {
                    clock.restart();
                    report(path, Working, total > 0 ? double(done) / double(total) : 0);
                }
                return !*cancelled;
            };
            const QFileInfo info(path);
            // Decryption writes under a temporary name: the real one is inside
            QSaveFile out(encrypting ? freeName(path + ".csort") : info.absolutePath() + "/." + info.completeBaseName() + ".part");
            if (!out.open(QIODevice::WriteOnly)) {
                report(path, Failed, 0, Document::CannotWrite);
                continue;
            }
            cs::CryptoError e;
            cs::Metadata meta;
            if (encrypting) {
                meta.name = info.fileName();
                meta.size = info.size();
                meta.modifiedMs = info.lastModified().toMSecsSinceEpoch();
                e = cs::seal(in, out, key, meta, progress);
            } else {
                cs::FileKey reused = key.copy();
                e = key.isNull() ? cs::CryptoError::WrongPassword : cs::unseal(in, out, reused, &meta, progress);
                if (e == cs::CryptoError::WrongPassword) {
                    // another salt than the last file: derive again
                    in.seek(0);
                    e = cs::unseal(in, out, password, digest, &meta, &key, progress);
                }
            }
            if (e != cs::CryptoError::None) {
                out.cancelWriting();
                report(path, e == cs::CryptoError::Cancelled ? Skipped : Failed, 0, Document::problemOf(e));
                continue;
            }
            QString target = out.fileName();
            if (!out.commit()) {
                report(path, Failed, 0, Document::CannotWrite);
                continue;
            }
            if (!encrypting) {
                QString name = safeFileName(meta.name);
                if (name.isEmpty())
                    name = info.completeBaseName();
                const QString final = freeName(info.absolutePath() + '/' + name);
                if (!QFile::rename(target, final)) {
                    QFile::remove(target);
                    report(path, Failed, 0, Document::CannotWrite);
                    continue;
                }
                target = final;
                QFile times(target);
                if (meta.modifiedMs && times.open(QIODevice::ReadWrite))
                    times.setFileTime(QDateTime::fromMSecsSinceEpoch(meta.modifiedMs), QFileDevice::FileModificationTime);
            }
            in.close();
            if (removeOriginals) {
                bool safe = true;
                if (encrypting) { // prove that it opens before deleting the source
                    QFile check(target);
                    struct Null : QIODevice {
                        qint64 readData(char *, qint64) override { return -1; }
                        qint64 writeData(const char *, qint64 n) override { return n; }
                    } null;
                    null.open(QIODevice::WriteOnly);
                    safe = check.open(QIODevice::ReadOnly) && cs::unseal(check, null, key, nullptr) == cs::CryptoError::None;
                }
                if (safe)
                    QFile::remove(path);
            }
            report(path, Finished, 1, 0, target);
        }
    });
    future.then(this, [this] {
        // after the last queued update
        QMetaObject::invokeMethod(this, [this] {
            m_running = false;
            emit changed();
            emit finished(done(), failures());
        }, Qt::QueuedConnection);
    });
}

int Batch::done() const
{
    return int(std::count_if(m_items.cbegin(), m_items.cend(), [](const Item &i) { return i.state == Finished; }));
}

int Batch::failures() const
{
    return int(std::count_if(m_items.cbegin(), m_items.cend(), [](const Item &i) { return i.state == Failed; }));
}

int Batch::encryptable() const
{
    return int(std::count_if(m_items.cbegin(), m_items.cend(), [](const Item &i) { return !i.encrypted && i.state != Finished; }));
}

int Batch::decryptable() const
{
    return int(std::count_if(m_items.cbegin(), m_items.cend(), [](const Item &i) { return i.encrypted && i.state != Finished; }));
}

qint64 Batch::totalSize() const
{
    qint64 sum = 0;
    for (const Item &i : m_items)
        sum += i.size;
    return sum;
}
