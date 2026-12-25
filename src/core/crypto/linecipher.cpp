// LoPHarp · CipherSort
#include "crypto/linecipher.h"

#include <sodium.h>
#include <utility>
#include <vector>

namespace cs {
namespace {

constexpr QLatin1String kPrefix("csort1$");
constexpr quint64 kLineKey = 3;
constexpr int kNonce = crypto_aead_xchacha20poly1305_ietf_NPUBBYTES;
constexpr int kTag = crypto_aead_xchacha20poly1305_ietf_ABYTES;
constexpr auto kUrl = QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals;

const unsigned char *u(const QByteArray &b) { return reinterpret_cast<const unsigned char *>(b.constData()); }
unsigned char *u(QByteArray &b) { return reinterpret_cast<unsigned char *>(b.data()); }

struct Parts
{
    QByteArray prefix; // everything before the box, authenticated with it
    KdfParams params;
    QByteArray salt;
    QByteArray box;
};

bool parse(QStringView line, Parts *p)
{
    const QByteArray text = line.trimmed().toLatin1();
    const QList<QByteArray> f = text.split('$');
    if (f.size() != 5 || f[0] != "csort1")
        return false;
    bool okPasses = false, okMemory = false;
    p->params.passes = f[1].toUInt(&okPasses);
    p->params.memoryKiB = f[2].toUInt(&okMemory);
    const auto salt = QByteArray::fromBase64Encoding(f[3], kUrl | QByteArray::AbortOnBase64DecodingErrors);
    const auto box = QByteArray::fromBase64Encoding(f[4], kUrl | QByteArray::AbortOnBase64DecodingErrors);
    if (!okPasses || !okMemory || !salt || !box)
        return false;
    p->salt = *salt;
    p->box = *box;
    p->prefix = text.left(text.lastIndexOf('$') + 1);
    return p->salt.size() == crypto_pwhash_SALTBYTES && p->box.size() >= kNonce + kTag;
}

}

bool isHiddenLine(QStringView line)
{
    return line.trimmed().startsWith(kPrefix);
}

CryptoError hideLines(const QStringList &lines, const QString &password, const KdfParams &params, QStringList *hidden)
{
    hidden->clear();
    FileKey key;
    if (const CryptoError e = FileKey::create(password, {}, params, &key); e != CryptoError::None)
        return e;
    const SecretBytes lineKey = key.subkey(kLineKey);
    const QByteArray prefix = QByteArray(kPrefix.data(), kPrefix.size()) + QByteArray::number(params.passes) + '$'
        + QByteArray::number(params.memoryKiB) + '$' + key.salt().toBase64(kUrl) + '$';

    QStringList result;
    result.reserve(lines.size());
    for (const QString &line : lines) {
        QByteArray plain = line.toUtf8();
        QByteArray box = randomBytes(kNonce);
        box.resize(kNonce + plain.size() + kTag);
        crypto_aead_xchacha20poly1305_ietf_encrypt(u(box) + kNonce, nullptr, u(plain), std::size_t(plain.size()),
                                                   u(prefix), std::size_t(prefix.size()), nullptr, u(box), lineKey.data());
        wipe(plain);
        result << QString::fromLatin1(prefix + box.toBase64(kUrl));
    }
    *hidden = result;
    return CryptoError::None;
}

CryptoError revealLines(const QStringList &lines, const QString &password, QStringList *plain)
{
    plain->clear();
    if (password.isEmpty())
        return CryptoError::EmptyPassword;

    std::vector<std::pair<QByteArray, SecretBytes>> keys;
    QStringList result;
    result.reserve(lines.size());
    bool any = false;
    for (const QString &line : lines) {
        if (!isHiddenLine(line)) {
            result << line;
            continue;
        }
        any = true;
        Parts p;
        if (!parse(line, &p))
            return CryptoError::Damaged;
        const SecretBytes *lineKey = nullptr;
        for (const auto &k : keys)
            if (k.first == p.prefix)
                lineKey = &k.second;
        if (!lineKey) {
            FileKey key;
            if (const CryptoError e = FileKey::restore(password, {}, p.params, p.salt, &key); e != CryptoError::None)
                return e;
            keys.emplace_back(p.prefix, key.subkey(kLineKey));
            lineKey = &keys.back().second;
        }
        QByteArray text(p.box.size() - kNonce - kTag, Qt::Uninitialized);
        if (crypto_aead_xchacha20poly1305_ietf_decrypt(u(text), nullptr, nullptr, u(p.box) + kNonce,
                                                       std::size_t(p.box.size() - kNonce), u(p.prefix),
                                                       std::size_t(p.prefix.size()), u(p.box), lineKey->data()) != 0)
            return CryptoError::WrongPassword; // or damage: one line has no separate check
        result << QString::fromUtf8(text);
        wipe(text);
    }
    if (!any)
        return CryptoError::NotEncrypted;
    *plain = result;
    return CryptoError::None;
}

}
