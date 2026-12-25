// LoPHarp · CipherSort
#pragma once
#include "crypto/container.h"

#include <QStringView>
#include <QStringList>

// Hides single lines inside an otherwise open list. A hidden line is ordinary
// text ("csort1$..."), so it can be sorted, copied and sent like any other.
namespace cs {

bool isHiddenLine(QStringView line);

// All lines of one call share a salt, so opening them costs one key.
CryptoError hideLines(const QStringList &lines, const QString &password, const KdfParams &params, QStringList *hidden);

// Lines that are not hidden stay as they are. Any failure leaves the result empty.
CryptoError revealLines(const QStringList &lines, const QString &password, QStringList *plain);

}
