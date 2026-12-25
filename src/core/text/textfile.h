// LoPHarp · CipherSort
#pragma once
#include <QByteArray>
#include <QString>
#include <QStringList>

namespace cs {

enum class LineEnd { Lf, CrLf, Cr };

struct TextFormat
{
    QString encoding = QStringLiteral("UTF-8"); // see encodings()
    LineEnd lineEnd = LineEnd::Lf;
    bool lastLineEnds = true; // the file ends with a line break
};

struct TextData
{
    QStringList lines;
    TextFormat format;
};

QStringList encodings();
QString lineEndName(LineEnd end);
LineEnd lineEndFromName(const QString &name);

bool looksBinary(const QByteArray &bytes);

// Finds out the encoding and the line ends by itself.
TextData decodeText(const QByteArray &bytes);
TextData decodeText(const QByteArray &bytes, const QString &encoding);

// Gives back the bytes it was read from when nothing was edited. lossy is set
// when some letters do not exist in the target encoding.
QByteArray encodeText(const QStringList &lines, const TextFormat &format, bool *lossy = nullptr);

}
