// LoPHarp · CipherSort
#include "crypto/legacy.h"

#include <QStringDecoder>

#include <algorithm>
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

// An old header is a known text XORed with the password, so undoing the text
// has to leave something a person could type.
bool headerFits(const QByteArray &head, const QByteArray &mark)
{
    const QByteArray key = mixed(head.left(mark.size()), mark);
    for (const char c : key) {
        const auto b = static_cast<unsigned char>(c);
        if (b < 0x20 || b == 0x7f)
            return false;
    }
    QStringDecoder utf8(QStringConverter::Utf8); // a letter cut off at the end is no error
    const QString text = utf8(key);
    return !utf8.hasError();
}

// Files that are binary by nature: old versions saved text lists.
bool ordinaryBinary(const QByteArray &head, const QString &fileName)
{
    static const char *const endings[] = {
        "jpg", "jpeg", "png", "gif", "bmp", "webp", "heic", "avif", "ico", "tif", "tiff", "psd",
        "mp3", "wav", "ogg", "flac", "m4a", "aac", "opus",
        "mp4", "m4v", "mov", "avi", "mkv", "webm", "3gp",
        "zip", "rar", "7z", "gz", "xz", "bz2", "zst", "tar", "iso", "deb", "rpm", "apk", "jar",
        "pdf", "doc", "docx", "xls", "xlsx", "ppt", "pptx", "odt", "ods", "odp", "epub",
        "exe", "dll", "so", "o", "a", "bin", "dat", "img", "appimage", "class", "pyc",
        "db", "sqlite", "ttf", "otf", "woff", "woff2"};
    const QByteArray ending = fileName.section(QLatin1Char('.'), -1).toLower().toLatin1();
    if (fileName.contains(QLatin1Char('.')) && std::any_of(std::begin(endings), std::end(endings), [&](const char *e) { return ending == e; }))
        return true;
    // the same without a telling name: MP4 and its kin, and anything starting with zeros
    return head.mid(4, 4) == "ftyp" || head.left(6).count('\0') > 1;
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
    if (ordinaryBinary(head, fileName) || !(headerFits(head, kV2Mark) || headerFits(head, kV1Mark)))
        return false;
    int control = 0;
    for (const char c : head) {
        const auto b = static_cast<unsigned char>(c);
        if (b < 0x20 && b != '\t' && b != '\n' && b != '\r')
            ++control;
    }
    return control * 50 > head.size();
}

}
