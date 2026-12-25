// LoPHarp · CipherSort
#pragma once
#include <QList>
#include <QString>
#include <QStringList>

namespace cs {

enum class Edit {
    Trim,
    CollapseSpaces,
    RemoveEmpty,
    Lower,
    Upper,
    Sentence,
    Reverse,
    Number,
    Around,        // a = text before, b = text after
    CutAround,     // the opposite of Around
    SplitBy,       // a = separator
    JoinWith,      // a = separator
    KeepLinks,
    KeepEmails,
    KeepPhones,
    KeepNumbers,
    CleanLinks,    // drop utm_... tags
    PdfRepair      // glue lines broken in the middle of a sentence
};

struct EditResult
{
    QStringList lines;
    QList<int> origin; // for every line: the line it came from
};

EditResult applyEdit(Edit edit, const QStringList &lines, const QString &a = {}, const QString &b = {});

struct SearchOptions
{
    QString text;
    bool matchCase = false;
    bool wholeWord = false;
    bool pattern = false; // a regular expression
};

struct Match
{
    int line = 0;
    int start = 0;
    int length = 0;
};

// error is empty unless the pattern is broken
QList<Match> findAll(const QStringList &lines, const SearchOptions &options, QString *error = nullptr, int limit = 100000);
QStringList replaceAll(const QStringList &lines, const SearchOptions &options, const QString &with, int *count);

struct ListStats
{
    int lines = 0;
    int empty = 0;
    int unique = 0;
    int links = 0;
    int hidden = 0;
    qint64 characters = 0;
};

ListStats statsOf(const QStringList &lines);

}
