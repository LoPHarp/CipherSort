// LoPHarp · CipherSort
#pragma once
#include "crypto/container.h"

// Whole files of any kind. The result is written next to the source under a
// free name and appears there only when it is complete.
namespace cs {

struct FileOutcome
{
    CryptoError error = CryptoError::None;
    QString target = {};
    bool originalRemoved = false;
};

// "report.pdf" -> "report (2).pdf" while the name is taken
QString freeName(const QString &path);
// The name comes from inside a file, so it must not lead out of the folder
QString safeFileName(const QString &name);

// The source is deleted only after the new file was read back.
FileOutcome encryptFile(const QString &path, const FileKey &key, bool removeOriginal, const Progress &progress = {});

// `key` is tried first and replaced when this file has another salt, so a
// folder of files made together costs one key derivation.
FileOutcome decryptFile(const QString &path, const QString &password, const QByteArray &keyFileDigest, FileKey *key,
                        bool removeOriginal, const Progress &progress = {});

}
