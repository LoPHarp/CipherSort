// LoPHarp · CipherSort
#include "text/textfile.h"

#include <QStringDecoder>
#include <QStringEncoder>
#include <algorithm>
#include <array>

namespace cs {
namespace {

const QString kUtf8 = QStringLiteral("UTF-8");
const QString kUtf8Bom = QStringLiteral("UTF-8 BOM");
const QString kUtf16Le = QStringLiteral("UTF-16 LE");
const QString kUtf16Be = QStringLiteral("UTF-16 BE");
const QString k1251 = QStringLiteral("Windows-1251");

// Windows-1251, 0x80..0xBF; 0xC0..0xFF is А..я in order
constexpr std::array<char16_t, 64> k1251Table = {
    0x0402, 0x0403, 0x201A, 0x0453, 0x201E, 0x2026, 0x2020, 0x2021, 0x20AC, 0x2030, 0x0409, 0x2039, 0x040A, 0x040C, 0x040B, 0x040F,
    0x0452, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x0098, 0x2122, 0x0459, 0x203A, 0x045A, 0x045C, 0x045B, 0x045F,
    0x00A0, 0x040E, 0x045E, 0x0408, 0x00A4, 0x0490, 0x00A6, 0x00A7, 0x0401, 0x00A9, 0x0404, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x0407,
    0x00B0, 0x00B1, 0x0406, 0x0456, 0x0491, 0x00B5, 0x00B6, 0x00B7, 0x0451, 0x2116, 0x0454, 0x00BB, 0x0458, 0x0405, 0x0455, 0x0457};

QString from1251(const QByteArray &bytes)
{
    QString text(bytes.size(), Qt::Uninitialized);
    for (qsizetype i = 0; i < bytes.size(); ++i) {
        const auto b = static_cast<unsigned char>(bytes[i]);
        text[i] = b < 0x80 ? QChar(b) : b < 0xC0 ? QChar(k1251Table[b - 0x80]) : QChar(char16_t(0x0410 + b - 0xC0));
    }
    return text;
}

QByteArray to1251(const QString &text, bool *lossy)
{
    QByteArray bytes(text.size(), Qt::Uninitialized);
    for (qsizetype i = 0; i < text.size(); ++i) {
        const char16_t c = text[i].unicode();
        if (c < 0x80) {
            bytes[i] = char(c);
        } else if (c >= 0x0410 && c <= 0x044F) {
            bytes[i] = char(c - 0x0410 + 0xC0);
        } else {
            const auto it = std::find(k1251Table.begin(), k1251Table.end(), c);
            if (it == k1251Table.end() && lossy)
                *lossy = true;
            bytes[i] = it == k1251Table.end() ? '?' : char(0x80 + (it - k1251Table.begin()));
        }
    }
    return bytes;
}

QString guess(const QByteArray &b)
{
    if (b.startsWith("\xEF\xBB\xBF"))
        return kUtf8Bom;
    if (b.startsWith("\xFF\xFE"))
        return kUtf16Le;
    if (b.startsWith("\xFE\xFF"))
        return kUtf16Be;
    QStringDecoder utf8(QStringDecoder::Utf8);
    const QString text = utf8(b);
    Q_UNUSED(text)
    return utf8.hasError() ? k1251 : kUtf8;
}

TextData split(const QString &text)
{
    TextData data;
    int crlf = 0, lf = 0, cr = 0;
    qsizetype start = 0;
    const qsizetype n = text.size();
    for (qsizetype i = 0; i < n; ++i) {
        const QChar c = text[i];
        if (c != '\n' && c != '\r')
            continue;
        data.lines << text.mid(start, i - start);
        if (c == '\n') {
            ++lf;
        } else if (i + 1 < n && text[i + 1] == '\n') {
            ++crlf;
            ++i;
        } else {
            ++cr;
        }
        start = i + 1;
    }
    data.format.lastLineEnds = start == n && n > 0;
    if (start < n)
        data.lines << text.mid(start);
    data.format.lineEnd = crlf > lf && crlf >= cr ? LineEnd::CrLf : cr > lf ? LineEnd::Cr : LineEnd::Lf;
    return data;
}

}

QStringList encodings()
{
    return {kUtf8, kUtf8Bom, kUtf16Le, kUtf16Be, k1251};
}

QString lineEndName(LineEnd end)
{
    return end == LineEnd::CrLf ? QStringLiteral("CRLF") : end == LineEnd::Cr ? QStringLiteral("CR") : QStringLiteral("LF");
}

LineEnd lineEndFromName(const QString &name)
{
    return name == "CRLF" ? LineEnd::CrLf : name == "CR" ? LineEnd::Cr : LineEnd::Lf;
}

bool looksBinary(const QByteArray &bytes)
{
    if (bytes.startsWith("\xFF\xFE") || bytes.startsWith("\xFE\xFF"))
        return false;
    return bytes.left(64 * 1024).contains('\0');
}

TextData decodeText(const QByteArray &bytes)
{
    return decodeText(bytes, guess(bytes));
}

TextData decodeText(const QByteArray &bytes, const QString &encoding)
{
    QString text;
    if (encoding == k1251) {
        text = from1251(bytes);
    } else {
        const auto kind = encoding == kUtf16Le ? QStringConverter::Utf16LE : encoding == kUtf16Be ? QStringConverter::Utf16BE : QStringConverter::Utf8;
        text = QStringDecoder(kind)(bytes); // drops the byte order mark
    }
    TextData data = split(text);
    data.format.encoding = encodings().contains(encoding) ? encoding : kUtf8;
    return data;
}

QByteArray encodeText(const QStringList &lines, const TextFormat &format, bool *lossy)
{
    if (lossy)
        *lossy = false;
    const QString end = format.lineEnd == LineEnd::CrLf ? QStringLiteral("\r\n") : format.lineEnd == LineEnd::Cr ? QStringLiteral("\r") : QStringLiteral("\n");
    QString text = lines.join(end);
    // one empty line without a break after it would vanish, so it gets one
    if (!lines.isEmpty() && (format.lastLineEnds || lines.last().isEmpty()))
        text += end;

    if (format.encoding == k1251)
        return to1251(text, lossy);
    if (format.encoding == kUtf16Le || format.encoding == kUtf16Be) {
        QStringEncoder encode(format.encoding == kUtf16Le ? QStringConverter::Utf16LE : QStringConverter::Utf16BE, QStringConverter::Flag::WriteBom);
        return encode(text);
    }
    QByteArray bytes = text.toUtf8();
    if (format.encoding == kUtf8Bom)
        bytes.prepend("\xEF\xBB\xBF");
    return bytes;
}

}
