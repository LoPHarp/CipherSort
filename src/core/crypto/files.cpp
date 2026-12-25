// LoPHarp · CipherSort
#include "crypto/files.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

namespace cs {

namespace {
struct Nowhere : QIODevice
{
    qint64 readData(char *, qint64) override { return -1; }
    qint64 writeData(const char *, qint64 n) override { return n; }
};
}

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

FileOutcome encryptFile(const QString &path, const FileKey &key, bool removeOriginal, const Progress &progress)
{
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly))
        return {CryptoError::ReadFailed};
    const QFileInfo info(path);
    QSaveFile out(freeName(path + ".csort"));
    if (!out.open(QIODevice::WriteOnly))
        return {CryptoError::WriteFailed};
    Metadata meta;
    meta.name = info.fileName();
    meta.size = info.size();
    meta.modifiedMs = info.lastModified().toMSecsSinceEpoch();
    const CryptoError e = seal(in, out, key, meta, progress);
    if (e != CryptoError::None) {
        out.cancelWriting();
        return {e};
    }
    FileOutcome result;
    result.target = out.fileName();
    if (!out.commit())
        return {CryptoError::WriteFailed};
    in.close();
    if (removeOriginal) {
        QFile check(result.target);
        Nowhere nowhere;
        nowhere.open(QIODevice::WriteOnly);
        if (check.open(QIODevice::ReadOnly) && unseal(check, nowhere, key, nullptr) == CryptoError::None)
            result.originalRemoved = QFile::remove(path);
    }
    return result;
}

FileOutcome decryptFile(const QString &path, const QString &password, const QByteArray &digest, FileKey *key, bool removeOriginal,
                        const Progress &progress)
{
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly))
        return {CryptoError::ReadFailed};
    const QFileInfo info(path);
    // under a temporary name first: the real one is inside
    QSaveFile out(freeName(info.absolutePath() + "/." + info.completeBaseName() + ".part"));
    if (!out.open(QIODevice::WriteOnly))
        return {CryptoError::WriteFailed};
    Metadata meta;
    CryptoError e = key->isNull() ? CryptoError::WrongPassword : unseal(in, out, *key, &meta, progress);
    if (e == CryptoError::WrongPassword) {
        in.seek(0);
        e = unseal(in, out, password, digest, &meta, key, progress);
    }
    if (e != CryptoError::None) {
        out.cancelWriting();
        return {e};
    }
    const QString part = out.fileName();
    if (!out.commit())
        return {CryptoError::WriteFailed};
    QString name = safeFileName(meta.name);
    if (name.isEmpty())
        name = info.completeBaseName();
    FileOutcome result;
    result.target = freeName(info.absolutePath() + '/' + name);
    if (!QFile::rename(part, result.target)) {
        QFile::remove(part);
        return {CryptoError::WriteFailed};
    }
    QFile times(result.target);
    if (meta.modifiedMs && times.open(QIODevice::ReadWrite))
        times.setFileTime(QDateTime::fromMSecsSinceEpoch(meta.modifiedMs), QFileDevice::FileModificationTime);
    in.close();
    if (removeOriginal)
        result.originalRemoved = QFile::remove(path);
    return result;
}

}
