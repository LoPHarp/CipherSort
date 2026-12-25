// LoPHarp · CipherSort
#pragma once
#include "crypto/secret.h"

#include <QByteArray>
#include <QIODevice>
#include <QString>
#include <functional>

namespace cs {

// the author's mark; nothing reads it
[[maybe_unused]] inline constexpr char kAuthorMark[] = "LoPHarp";

enum class CryptoError {
    None,
    EmptyPassword,
    WrongPassword,
    NeedsKeyFile,
    NotEncrypted,
    NewerVersion,
    UnsafeParameters,
    Damaged,
    Truncated,
    OutOfMemory,
    ReadFailed,
    WriteFailed,
    Cancelled
};

// How expensive one password guess is.
struct KdfParams
{
    quint32 passes = 3;
    quint32 memoryKiB = 256 * 1024;

    static KdfParams fast() { return {3, 64 * 1024}; }
    static KdfParams strong() { return {3, 256 * 1024}; }
    static KdfParams maximum() { return {4, 1024 * 1024}; }

    bool isSafe() const;
    bool operator==(const KdfParams &o) const { return passes == o.passes && memoryKiB == o.memoryKiB; }
};

// Travels encrypted, so the outside world does not see even the file name.
struct Metadata
{
    QString name;
    qint64 size = -1;
    qint64 modifiedMs = 0;
    bool isText = false;
    QString encoding;
    QString lineEnd;
};

// A derived key together with the salt it was derived from. Lets an open
// document be saved again without keeping the password around.
class FileKey
{
public:
    static CryptoError create(const QString &password, const QByteArray &keyFileDigest,
                              const KdfParams &params, FileKey *key);
    static CryptoError restore(const QString &password, const QByteArray &keyFileDigest,
                               const KdfParams &params, const QByteArray &salt, FileKey *key);

    bool isNull() const { return m_master.isNull(); }
    const QByteArray &salt() const { return m_salt; }
    const KdfParams &params() const { return m_params; }
    bool usesKeyFile() const { return m_usesKeyFile; }
    SecretBytes subkey(quint64 id) const;
    FileKey copy() const;
    void clear();

private:
    SecretBytes m_master;
    QByteArray m_salt;
    KdfParams m_params;
    bool m_usesKeyFile = false;
};

struct ContainerHeader
{
    static constexpr int Size = 80;
    int version = 0;
    KdfParams params;
    bool usesKeyFile = false;
    QByteArray salt;
};

// Returns false to stop the work.
using Progress = std::function<bool(qint64 done, qint64 total)>;

// Fingerprint of a key file: any file, any size.
CryptoError keyFileDigest(QIODevice &file, QByteArray *digest);

bool looksEncrypted(const QByteArray &head);
CryptoError readHeader(const QByteArray &head, ContainerHeader *header);

CryptoError seal(QIODevice &in, QIODevice &out, const FileKey &key,
                 const Metadata &meta, const Progress &progress = {});

CryptoError unseal(QIODevice &in, QIODevice &out, const FileKey &key,
                   Metadata *meta, const Progress &progress = {});

// Password version: reads the header, derives the key, decrypts.
CryptoError unseal(QIODevice &in, QIODevice &out, const QString &password,
                   const QByteArray &keyFileDigest, Metadata *meta,
                   FileKey *key = nullptr, const Progress &progress = {});

// The same container as text that survives a messenger or an e-mail.
QByteArray toArmor(const QByteArray &container);
QByteArray fromArmor(const QByteArray &text);
bool looksArmored(const QByteArray &text);

}
