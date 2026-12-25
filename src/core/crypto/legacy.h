// LoPHarp · CipherSort
#pragma once
#include <QByteArray>
#include <QString>

// Files made by CipherSort 1.0 (console, XOR) and 2.0 (RC4 or XOR).
// Reading only: these ciphers are broken, nothing is ever written in them.
namespace cs {

enum class LegacyKind { None, V1Xor, V2Xor, V2Rc4 };

struct LegacyResult
{
    LegacyKind kind = LegacyKind::None; // None: not an old file or a wrong password
    QByteArray plain;
};

LegacyResult openLegacy(const QByteArray &file, const QString &password);

// How many first characters of the password anyone could read straight from
// such a file, because the header was a known text mixed with the password.
int leakedPasswordBytes(LegacyKind kind);

// The old formats have no open marker, so this is a guess: not text, a header
// that a typed password could have made and not a known kind of file, or the
// name the console version gave its files.
bool maybeLegacy(const QByteArray &head, const QString &fileName);

}
