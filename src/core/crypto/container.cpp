// LoPHarp · CipherSort
#include "crypto/container.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QtEndian>
#include <sodium.h>
#include <cstring>

// Byte layout: docs/FORMAT.md. Change the version when anything here changes.
namespace cs {
namespace {

constexpr char kMagic[8] = {char(0x89), 'C', 'S', 'O', 'R', 'T', 0x1a, '\n'};
constexpr int kVersion = 3;
constexpr char kKdfArgon2id = 1;
constexpr char kCipherXChaCha = 1;
constexpr char kFlagKeyFile = 1;

constexpr int kAtVersion = 8;
constexpr int kAtFlags = 11;
constexpr int kAtPasses = 12;
constexpr int kAtMemory = 16;
constexpr int kAtSalt = 20;
constexpr int kAtStream = 36;
constexpr int kAtMetaSize = 60;
constexpr int kAtMac = 64;
constexpr int kSaltSize = 16;
constexpr int kMacSize = 16;

constexpr qint64 kChunk = 64 * 1024;
constexpr int kTagSize = crypto_secretstream_xchacha20poly1305_ABYTES;
constexpr quint32 kMaxMeta = 64 * 1024;

constexpr char kKdfContext[9] = "CSORTv3_";
constexpr quint64 kStreamKey = 1;
constexpr quint64 kHeaderKey = 2;

static_assert(crypto_pwhash_SALTBYTES == kSaltSize);
static_assert(crypto_secretstream_xchacha20poly1305_HEADERBYTES == kAtMetaSize - kAtStream);
static_assert(ContainerHeader::Size == kAtMac + kMacSize);

const unsigned char *u(const QByteArray &b) { return reinterpret_cast<const unsigned char *>(b.constData()); }
unsigned char *u(QByteArray &b) { return reinterpret_cast<unsigned char *>(b.data()); }

QByteArray headerMac(const QByteArray &header, const FileKey &key)
{
    const SecretBytes macKey = key.subkey(kHeaderKey);
    QByteArray mac(kMacSize, Qt::Uninitialized);
    crypto_generichash(u(mac), kMacSize, u(header), kAtMac, macKey.data(), macKey.size());
    return mac;
}

QByteArray packMeta(const Metadata &m)
{
    QJsonObject o;
    if (!m.name.isEmpty())
        o["name"] = m.name;
    if (m.size >= 0)
        o["size"] = double(m.size);
    if (m.modifiedMs)
        o["modified"] = double(m.modifiedMs);
    if (m.isText) {
        o["text"] = true;
        o["encoding"] = m.encoding;
        o["eol"] = m.lineEnd;
    }
    QByteArray json = QJsonDocument(o).toJson(QJsonDocument::Compact);
    // hide the exact length of the file name
    const int padded = (int(json.size()) / 256 + 1) * 256;
    json.append(padded - json.size(), ' ');
    return json;
}

Metadata unpackMeta(const QByteArray &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json.trimmed()).object();
    Metadata m;
    m.name = o["name"].toString();
    m.size = o.contains("size") ? qint64(o["size"].toDouble()) : -1;
    m.modifiedMs = qint64(o["modified"].toDouble());
    m.isText = o["text"].toBool();
    m.encoding = o["encoding"].toString();
    m.lineEnd = o["eol"].toString();
    return m;
}

// Fills the buffer unless the device ends first. Returns -1 on a read error.
qint64 readFull(QIODevice &in, char *to, qint64 want)
{
    qint64 got = 0;
    while (got < want) {
        const qint64 n = in.read(to + got, want - got);
        if (n < 0)
            return -1;
        if (n == 0 && !in.waitForReadyRead(0))
            break;
        got += n;
    }
    return got;
}

bool writeFull(QIODevice &out, const QByteArray &bytes)
{
    return out.write(bytes) == bytes.size();
}

struct Stream
{
    crypto_secretstream_xchacha20poly1305_state state;
    ~Stream() { sodium_memzero(&state, sizeof state); }
};

}

bool KdfParams::isSafe() const
{
    // The numbers come from an untrusted file: never let one ask for more
    // than 2 GiB or for hours of work.
    return passes >= 1 && passes <= 16 && memoryKiB >= 8 * 1024 && memoryKiB <= 2 * 1024 * 1024;
}

CryptoError FileKey::create(const QString &password, const QByteArray &digest, const KdfParams &params, FileKey *key)
{
    return restore(password, digest, params, randomBytes(kSaltSize), key);
}

CryptoError FileKey::restore(const QString &password, const QByteArray &digest, const KdfParams &params,
                             const QByteArray &salt, FileKey *key)
{
    if (password.isEmpty())
        return CryptoError::EmptyPassword;
    if (!params.isSafe() || salt.size() != kSaltSize)
        return CryptoError::UnsafeParameters;
    if (!initCrypto())
        return CryptoError::OutOfMemory;

    SecretBytes secret = passwordBytes(password);
    if (!digest.isEmpty()) {
        SecretBytes mixed(crypto_generichash_BYTES);
        crypto_generichash(mixed.data(), mixed.size(), secret.data(), secret.size(), u(digest), std::size_t(digest.size()));
        secret = std::move(mixed);
    }

    SecretBytes master(crypto_kdf_KEYBYTES);
    if (crypto_pwhash(master.data(), master.size(), reinterpret_cast<const char *>(secret.data()), secret.size(),
                      u(salt), params.passes, std::size_t(params.memoryKiB) * 1024, crypto_pwhash_ALG_ARGON2ID13) != 0)
        return CryptoError::OutOfMemory;

    key->m_master = std::move(master);
    key->m_salt = salt;
    key->m_params = params;
    key->m_usesKeyFile = !digest.isEmpty();
    return CryptoError::None;
}

SecretBytes FileKey::subkey(quint64 id) const
{
    SecretBytes result(crypto_secretstream_xchacha20poly1305_KEYBYTES);
    crypto_kdf_derive_from_key(result.data(), result.size(), id, kKdfContext, m_master.data());
    return result;
}

FileKey FileKey::copy() const
{
    FileKey k;
    k.m_master = m_master.copy();
    k.m_salt = m_salt;
    k.m_params = m_params;
    k.m_usesKeyFile = m_usesKeyFile;
    return k;
}

void FileKey::clear()
{
    *this = FileKey();
}

CryptoError keyFileDigest(QIODevice &file, QByteArray *digest)
{
    initCrypto();
    crypto_generichash_state state;
    crypto_generichash_init(&state, nullptr, 0, crypto_generichash_BYTES);
    QByteArray buffer(int(kChunk), Qt::Uninitialized);
    qint64 total = 0;
    for (;;) {
        const qint64 n = readFull(file, buffer.data(), buffer.size());
        if (n < 0)
            return CryptoError::ReadFailed;
        if (n == 0)
            break;
        crypto_generichash_update(&state, u(buffer), std::size_t(n));
        total += n;
    }
    if (total == 0)
        return CryptoError::ReadFailed; // an empty file adds nothing, better say so
    digest->resize(crypto_generichash_BYTES);
    crypto_generichash_final(&state, u(*digest), crypto_generichash_BYTES);
    wipe(buffer);
    return CryptoError::None;
}

bool looksEncrypted(const QByteArray &head)
{
    return head.size() >= int(sizeof kMagic) && std::memcmp(head.constData(), kMagic, sizeof kMagic) == 0;
}

CryptoError readHeader(const QByteArray &head, ContainerHeader *header)
{
    if (!looksEncrypted(head))
        return CryptoError::NotEncrypted;
    if (head.size() <= kAtVersion)
        return CryptoError::Truncated;
    header->version = uchar(head[kAtVersion]);
    if (header->version > kVersion)
        return CryptoError::NewerVersion;
    if (head.size() < ContainerHeader::Size)
        return CryptoError::Truncated;
    if (header->version != kVersion || head[kAtVersion + 1] != kKdfArgon2id || head[kAtVersion + 2] != kCipherXChaCha
        || (head[kAtFlags] & ~kFlagKeyFile))
        return CryptoError::Damaged;
    header->usesKeyFile = head[kAtFlags] & kFlagKeyFile;
    header->params.passes = qFromLittleEndian<quint32>(head.constData() + kAtPasses);
    header->params.memoryKiB = qFromLittleEndian<quint32>(head.constData() + kAtMemory);
    header->salt = head.mid(kAtSalt, kSaltSize);
    if (!header->params.isSafe())
        return CryptoError::UnsafeParameters;
    if (qFromLittleEndian<quint32>(head.constData() + kAtMetaSize) > kMaxMeta)
        return CryptoError::Damaged;
    return CryptoError::None;
}

CryptoError seal(QIODevice &in, QIODevice &out, const FileKey &key, const Metadata &meta, const Progress &progress)
{
    if (key.isNull())
        return CryptoError::EmptyPassword;

    const QByteArray metaPlain = packMeta(meta);
    QByteArray header(ContainerHeader::Size, 0);
    std::memcpy(header.data(), kMagic, sizeof kMagic);
    header[kAtVersion] = kVersion;
    header[kAtVersion + 1] = kKdfArgon2id;
    header[kAtVersion + 2] = kCipherXChaCha;
    header[kAtFlags] = key.usesKeyFile() ? kFlagKeyFile : 0;
    qToLittleEndian<quint32>(key.params().passes, header.data() + kAtPasses);
    qToLittleEndian<quint32>(key.params().memoryKiB, header.data() + kAtMemory);
    std::memcpy(header.data() + kAtSalt, key.salt().constData(), kSaltSize);
    qToLittleEndian<quint32>(quint32(metaPlain.size()), header.data() + kAtMetaSize);

    Stream stream;
    {
        const SecretBytes streamKey = key.subkey(kStreamKey);
        crypto_secretstream_xchacha20poly1305_init_push(&stream.state, u(header) + kAtStream, streamKey.data());
    }
    header.replace(kAtMac, kMacSize, headerMac(header, key));
    if (!writeFull(out, header))
        return CryptoError::WriteFailed;

    QByteArray sealedMeta(metaPlain.size() + kTagSize, Qt::Uninitialized);
    crypto_secretstream_xchacha20poly1305_push(&stream.state, u(sealedMeta), nullptr, u(metaPlain),
                                               std::size_t(metaPlain.size()), u(header), std::size_t(header.size()),
                                               crypto_secretstream_xchacha20poly1305_TAG_PUSH);
    if (!writeFull(out, sealedMeta))
        return CryptoError::WriteFailed;

    const qint64 total = in.isSequential() ? -1 : in.size();
    qint64 done = 0;
    QByteArray current(int(kChunk), Qt::Uninitialized), next(int(kChunk), Qt::Uninitialized);
    qint64 have = readFull(in, current.data(), kChunk);
    CryptoError result = CryptoError::None;
    // one chunk ahead, so the last one can be marked as last
    while (have >= 0) {
        const qint64 ahead = have == kChunk ? readFull(in, next.data(), kChunk) : 0;
        if (ahead < 0) {
            have = -1;
            break;
        }
        const bool last = ahead == 0;
        QByteArray box(int(have) + kTagSize, Qt::Uninitialized);
        crypto_secretstream_xchacha20poly1305_push(&stream.state, u(box), nullptr, u(current), std::size_t(have), nullptr, 0,
                                                   last ? crypto_secretstream_xchacha20poly1305_TAG_FINAL
                                                        : crypto_secretstream_xchacha20poly1305_TAG_MESSAGE);
        if (!writeFull(out, box)) {
            result = CryptoError::WriteFailed;
            break;
        }
        done += have;
        if (progress && !progress(done, total)) {
            result = CryptoError::Cancelled;
            break;
        }
        if (last)
            break;
        current.swap(next);
        have = ahead;
    }
    wipe(current);
    wipe(next);
    return have < 0 ? CryptoError::ReadFailed : result;
}

static CryptoError unsealBody(QIODevice &in, QIODevice &out, const QByteArray &header, const FileKey &key,
                              Metadata *meta, const Progress &progress)
{
    if (sodium_memcmp(headerMac(header, key).constData(), header.constData() + kAtMac, kMacSize) != 0)
        return CryptoError::WrongPassword;

    Stream stream;
    {
        const SecretBytes streamKey = key.subkey(kStreamKey);
        if (crypto_secretstream_xchacha20poly1305_init_pull(&stream.state, u(header) + kAtStream, streamKey.data()) != 0)
            return CryptoError::Damaged;
    }

    const quint32 metaSize = qFromLittleEndian<quint32>(header.constData() + kAtMetaSize);
    QByteArray box(int(metaSize) + kTagSize, Qt::Uninitialized);
    qint64 got = readFull(in, box.data(), box.size());
    if (got < 0)
        return CryptoError::ReadFailed;
    if (got < box.size())
        return CryptoError::Truncated;
    QByteArray plain(int(metaSize), Qt::Uninitialized);
    unsigned char tag = 0;
    if (crypto_secretstream_xchacha20poly1305_pull(&stream.state, u(plain), nullptr, &tag, u(box), std::size_t(got),
                                                   u(header), std::size_t(header.size())) != 0
        || tag != crypto_secretstream_xchacha20poly1305_TAG_PUSH)
        return CryptoError::Damaged;
    if (meta)
        *meta = unpackMeta(plain);

    const qint64 total = in.isSequential() ? -1 : in.size();
    qint64 done = ContainerHeader::Size + got;
    box.resize(int(kChunk) + kTagSize);
    plain.resize(int(kChunk));
    CryptoError result = CryptoError::None;
    for (;;) {
        got = readFull(in, box.data(), box.size());
        if (got < 0) {
            result = CryptoError::ReadFailed;
            break;
        }
        if (got < kTagSize) {
            result = CryptoError::Truncated; // the chunk marked as last never came
            break;
        }
        unsigned long long size = 0;
        if (crypto_secretstream_xchacha20poly1305_pull(&stream.state, u(plain), &size, &tag, u(box), std::size_t(got), nullptr, 0) != 0) {
            result = CryptoError::Damaged;
            break;
        }
        if (out.write(plain.constData(), qint64(size)) != qint64(size)) {
            result = CryptoError::WriteFailed;
            break;
        }
        done += got;
        if (progress && !progress(done, total)) {
            result = CryptoError::Cancelled;
            break;
        }
        if (tag == crypto_secretstream_xchacha20poly1305_TAG_FINAL) {
            char extra;
            if (in.read(&extra, 1) > 0)
                result = CryptoError::Damaged;
            break;
        }
    }
    wipe(plain);
    return result;
}

CryptoError unseal(QIODevice &in, QIODevice &out, const FileKey &key, Metadata *meta, const Progress &progress)
{
    if (key.isNull())
        return CryptoError::EmptyPassword;
    const QByteArray head = in.read(ContainerHeader::Size);
    ContainerHeader header;
    if (const CryptoError e = readHeader(head, &header); e != CryptoError::None)
        return e;
    if (header.salt != key.salt() || !(header.params == key.params()) || header.usesKeyFile != key.usesKeyFile())
        return CryptoError::WrongPassword;
    return unsealBody(in, out, head, key, meta, progress);
}

CryptoError unseal(QIODevice &in, QIODevice &out, const QString &password, const QByteArray &digest,
                   Metadata *meta, FileKey *keyOut, const Progress &progress)
{
    const QByteArray head = in.read(ContainerHeader::Size);
    ContainerHeader header;
    if (const CryptoError e = readHeader(head, &header); e != CryptoError::None)
        return e;
    if (password.isEmpty())
        return CryptoError::EmptyPassword;
    if (header.usesKeyFile && digest.isEmpty())
        return CryptoError::NeedsKeyFile;

    FileKey key;
    // a key file chosen for a file that never had one is simply ignored
    if (const CryptoError e = FileKey::restore(password, header.usesKeyFile ? digest : QByteArray(), header.params, header.salt, &key);
        e != CryptoError::None)
        return e;
    const CryptoError e = unsealBody(in, out, head, key, meta, progress);
    if (e == CryptoError::None && keyOut)
        *keyOut = std::move(key);
    return e;
}

static const QByteArray kArmorBegin = "-----BEGIN CIPHERSORT-----";
static const QByteArray kArmorEnd = "-----END CIPHERSORT-----";

QByteArray toArmor(const QByteArray &container)
{
    const QByteArray b64 = container.toBase64();
    QByteArray text = kArmorBegin + '\n';
    for (int i = 0; i < b64.size(); i += 64)
        text += b64.mid(i, 64) + '\n';
    return text + kArmorEnd + '\n';
}

bool looksArmored(const QByteArray &text)
{
    const auto begin = text.indexOf(kArmorBegin);
    return begin >= 0 && text.indexOf(kArmorEnd, begin) > begin;
}

QByteArray fromArmor(const QByteArray &text)
{
    if (!looksArmored(text))
        return {};
    const auto begin = text.indexOf(kArmorBegin) + kArmorBegin.size();
    QByteArray body = text.mid(begin, text.indexOf(kArmorEnd, begin) - begin);
    body = body.simplified().replace(' ', "");
    const auto decoded = QByteArray::fromBase64Encoding(body, QByteArray::AbortOnBase64DecodingErrors);
    return decoded ? *decoded : QByteArray();
}

}
