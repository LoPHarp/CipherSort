// LoPHarp · CipherSort
#include "crypto/legacy.h"

#include <array>
#include <numeric>
#include <utility>

namespace cs {
namespace {

const QByteArray kV1Mark = "CHECK_PASS_OK";
const QByteArray kV2Mark = "CPSORT";

QByteArray mixed(const QByteArray &data, const QByteArray &key)
{
    QByteArray out = data;
    for (qsizetype i = 0; i < out.size(); ++i)
        out[i] = char(out[i] ^ key[i % key.size()]);
    return out;
}

QByteArray rc4(const QByteArray &data, const QByteArray &key)
{
    std::array<unsigned char, 256> s;
    std::iota(s.begin(), s.end(), static_cast<unsigned char>(0));
    unsigned j = 0;
    for (unsigned i = 0; i < 256; ++i) {
        j = (j + s[i] + static_cast<unsigned char>(key[qsizetype(i) % key.size()])) % 256;
        std::swap(s[i], s[j]);
    }
    QByteArray out = data;
    unsigned i = 0;
    j = 0;
    for (char &c : out) {
        i = (i + 1) % 256;
        j = (j + s[i]) % 256;
        std::swap(s[i], s[j]);
        c = char(c ^ s[(s[i] + s[j]) % 256]);
    }
    return out;
}

}

LegacyResult openLegacy(const QByteArray &file, const QString &password)
{
    const QByteArray key = password.toUtf8();
    if (key.isEmpty())
        return {};

    const QByteArray head = mixed(file.left(kV1Mark.size()), key);
    if (head == kV1Mark)
        return {LegacyKind::V1Xor, mixed(file, key).mid(kV1Mark.size())};

    if (head.startsWith(kV2Mark) && head.size() > kV2Mark.size()) {
        // the 2.0 body starts the key over, as if there were no header
        const QByteArray body = file.mid(kV2Mark.size() + 1);
        if (head[kV2Mark.size()] == 'X')
            return {LegacyKind::V2Xor, mixed(body, key)};
        if (head[kV2Mark.size()] == 'R')
            return {LegacyKind::V2Rc4, rc4(body, key)};
    }
    return {};
}

int leakedPasswordBytes(LegacyKind kind)
{
    switch (kind) {
    case LegacyKind::V1Xor: return int(kV1Mark.size());
    case LegacyKind::V2Xor:
    case LegacyKind::V2Rc4: return int(kV2Mark.size()) + 1;
    case LegacyKind::None: break;
    }
    return 0;
}

bool maybeLegacy(const QByteArray &head, const QString &fileName)
{
    if (head.size() <= kV2Mark.size())
        return false;
    if (fileName.startsWith(QLatin1String("Crypted_")))
        return true;
    int control = 0;
    for (const char c : head) {
        const auto b = static_cast<unsigned char>(c);
        if (b < 0x20 && b != '\t' && b != '\n' && b != '\r')
            ++control;
    }
    return control * 50 > head.size();
}

}
