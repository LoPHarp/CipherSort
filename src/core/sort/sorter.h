// LoPHarp · CipherSort
#pragma once
#include <QList>
#include <QString>
#include <QStringList>
#include <functional>

namespace cs {

enum class GroupBy { None, Prefix, FirstLetter, Site, Column, Length, Same };
enum class OrderBy { Original, Alphabet, Number, Date, Length, Random };
enum class GroupOrder { ByName, BySize, AsMet };
enum class Duplicates { Keep, Remove, MoveToEnd };
enum class SameWhen { Exact, IgnoreCase, SameLink };

struct SortOptions
{
    GroupBy groupBy = GroupBy::None;
    int prefixLength = 5;
    QString separator = QStringLiteral(";"); // for GroupBy::Column
    int column = 1;                          // counted from one
    GroupOrder groupOrder = GroupOrder::ByName;

    OrderBy orderBy = OrderBy::Alphabet;
    bool descending = false;
    quint32 seed = 0; // for OrderBy::Random

    Duplicates duplicates = Duplicates::Keep;
    SameWhen sameWhen = SameWhen::Exact;

    bool matchCase = false;
    bool trim = true;
    bool dropEmpty = true;
    bool headers = false;

    QString locale;             // rules of the alphabet, empty = system
    QString duplicatesTitle = QStringLiteral("DUPLICATES");
    QString otherTitle = QStringLiteral("OTHER"); // lines without a site or a column
};

struct SortedGroup
{
    QString name;
    int first = 0; // in SortResult::lines, headers not counted in
    int count = 0;
    bool isDuplicates = false;
};

struct SortResult
{
    QStringList lines;
    QList<int> origin;  // for every line: where it was, -1 for headers and gaps
    QList<int> groupOf; // for every line: its group, -1 for headers and gaps
    QList<SortedGroup> groups;
    QList<int> removed; // lines dropped as duplicates
    int duplicates = 0; // found, whatever was done with them
    int emptyDropped = 0;
    int headersDropped = 0; // headers left by an earlier sort
};

SortResult sortLines(const QStringList &lines, const SortOptions &options);

bool isGroupHeader(const QString &line);

}
