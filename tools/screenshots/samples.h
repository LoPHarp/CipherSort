// LoPHarp · CipherSort
#pragma once
#include <QString>

// Names inside the made-up folder, in the language of the pictures
struct Samples
{
    QString folder, bookmarks, week, spending, games, codes, backup, guest;

    explicit Samples(const QString &language);
    void write(const QString &root) const;

private:
    QString m_week, m_spending, m_codes, m_guest;
};
