#pragma once

#include <QByteArray>
#include <QCollator>

namespace cs {

// A key made once per line: comparing two keys gives the alphabetical order of the lines.
// On Windows Qt keeps the bytes of such a key in pairs and compares each pair back to front,
// which mixes the lines up, so there the key is made here and compared byte by byte.
#ifdef Q_OS_WIN
using TextKey = QByteArray;
#else
using TextKey = QCollatorSortKey;
#endif

TextKey textKey(const QCollator &collator, const QString &text);

} // namespace cs
