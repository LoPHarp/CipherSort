// LoPHarp · CipherSort
#include "sort/keys.h"
#include "sort/sorter.h"

#include <QCollator>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QtTest>

using namespace cs;

static SortOptions opt(GroupBy g, OrderBy o)
{
    SortOptions s;
    s.groupBy = g;
    s.orderBy = o;
    s.locale = "ru_UA";
    return s;
}

class TestSorter : public QObject
{
    Q_OBJECT
private slots:
    void alphabetIsNaturalAndIgnoresCase()
    {
        const auto r = sortLines({"item10", "Item2", "item1"}, opt(GroupBy::None, OrderBy::Alphabet));
        QCOMPARE(r.lines, QStringList({"item1", "Item2", "item10"}));
        QCOMPARE(r.origin, QList<int>({2, 1, 0}));
        QCOMPARE(sortLines({"ёлка", "Ель", "жук", "арбуз"}, opt(GroupBy::None, OrderBy::Alphabet)).lines,
                 QStringList({"арбуз", "ёлка", "Ель", "жук"}));
    }
    void naturalWithoutASystemLanguage()
    {
        SortOptions o = opt(GroupBy::None, OrderBy::Alphabet);
        o.locale = "C";
        QCOMPARE(sortLines({"file10", "File2", "ежи", "ёж"}, o).lines, QStringList({"File2", "file10", "ёж", "ежи"}));
    }
    // Qt 6.8 has keys for sorting that give another order on Windows and macOS
    void sameOrderAsTheSystem_data()
    {
        QTest::addColumn<QString>("locale");
        for (const char *name : {"ru_UA", "uk_UA", "en_US", "el_GR"})
            QTest::newRow(name) << name;
    }
    void sameOrderAsTheSystem()
    {
        QFETCH(QString, locale);
        const QStringList letters = {"a", "B", "z", "é", "0", "7", "10", "2", "а", "Б", "ё", "е", "ж", "ґ", "г", "і", "и", "ї", "я", "α", "Ά", "β", "ω", " ", "-", "_", "."};
        QRandomGenerator rng(7);
        QStringList lines;
        for (int i = 0; i < 3000; ++i) {
            QString word;
            for (int n = rng.bounded(1, 7); n > 0; --n)
                word += letters[rng.bounded(int(letters.size()))];
            if (!word.trimmed().isEmpty())
                lines << word.trimmed();
        }
        SortOptions o = opt(GroupBy::None, OrderBy::Alphabet);
        o.locale = locale;
        const QStringList sorted = sortLines(lines, o).lines;
        QCOMPARE(sorted.size(), lines.size());
        QCollator system{QLocale(locale)};
        system.setNumericMode(true);
        system.setCaseSensitivity(Qt::CaseInsensitive);
        for (qsizetype i = 1; i < sorted.size(); ++i)
            QVERIFY2(system.compare(sorted[i - 1], sorted[i]) <= 0, qPrintable(sorted[i - 1] + " | " + sorted[i]));
    }
    void descendingKeepsEqualLinesInOrder()
    {
        SortOptions o = opt(GroupBy::None, OrderBy::Length);
        o.descending = true;
        QCOMPARE(sortLines({"aa", "bbb", "cc", "d"}, o).lines, QStringList({"bbb", "aa", "cc", "d"}));
    }
    // the four methods of version 2.0
    void prefixGroups()
    {
        SortOptions o = opt(GroupBy::Prefix, OrderBy::Original);
        o.prefixLength = 3;
        const auto r = sortLines({"foo 2", "bar 1", "foo 1", "Bar 0"}, o);
        QCOMPARE(r.lines, QStringList({"bar 1", "Bar 0", "foo 2", "foo 1"}));
        QCOMPARE(r.groups.size(), 2);
        QCOMPARE(r.groups[0].name, QString("bar"));
        QCOMPARE(r.groups[1].first, 2);
        QCOMPARE(r.groupOf, QList<int>({0, 0, 1, 1}));
    }
    void prefixAndAlphabet()
    {
        SortOptions o = opt(GroupBy::Prefix, OrderBy::Alphabet);
        o.prefixLength = 3;
        QCOMPARE(sortLines({"foo 2", "bar 1", "foo 1", "Bar 0"}, o).lines, QStringList({"Bar 0", "bar 1", "foo 1", "foo 2"}));
    }
    void sameLinesTogether()
    {
        const auto r = sortLines({"b", "a", "b", "c", "a"}, opt(GroupBy::Same, OrderBy::Original));
        QCOMPARE(r.lines, QStringList({"a", "a", "b", "b", "c"}));
    }
    void prefixNeverCutsALetter()
    {
        SortOptions o = opt(GroupBy::Prefix, OrderBy::Original);
        o.prefixLength = 1;
        const auto r = sortLines({"йод", "йога", QString::fromUtf8("👩‍💻 dev"), QString::fromUtf8("👩‍💻 ops")}, o);
        QCOMPARE(r.groups.size(), 2);
        QCOMPARE(r.groups[1].name.isEmpty() ? r.groups[0].count : r.groups[1].count, 2);
    }
    void bySite()
    {
        const auto r = sortLines({"https://github.com/b", "note", "http://www.example.com/1", "https://github.com/a"}, opt(GroupBy::Site, OrderBy::Alphabet));
        QCOMPARE(r.lines, QStringList({"http://www.example.com/1", "https://github.com/a", "https://github.com/b", "note"}));
        QCOMPARE(r.groups[1].name, QString("github.com"));
        QCOMPARE(r.groups[2].name, QString("OTHER"));
    }
    void byColumnAndSize()
    {
        SortOptions o = opt(GroupBy::Column, OrderBy::Original);
        o.column = 2;
        o.groupOrder = GroupOrder::BySize;
        const auto r = sortLines({"1;red", "2; blue", "3;blue", "4"}, o);
        QCOMPARE(r.lines, QStringList({"2; blue", "3;blue", "1;red", "4"}));
    }
    void byNumberAndDate()
    {
        QCOMPARE(sortLines({"b 10", "a 9,5", "нет числа", "c -3", "d 1 200"}, opt(GroupBy::None, OrderBy::Number)).lines,
                 QStringList({"c -3", "a 9,5", "b 10", "d 1 200", "нет числа"}));
        SortOptions down = opt(GroupBy::None, OrderBy::Number);
        down.descending = true;
        QCOMPARE(sortLines({"x", "1", "2"}, down).lines, QStringList({"2", "1", "x"}));
        QCOMPARE(sortLines({"01.02.2026 b", "2025-12-31 a", "31.01.2026 23:00", "no date"}, opt(GroupBy::None, OrderBy::Date)).lines,
                 QStringList({"2025-12-31 a", "31.01.2026 23:00", "01.02.2026 b", "no date"}));
    }
    void numbersAndDates()
    {
        QCOMPARE(firstNumber("цена 1 250,50 грн").value(), 1250.5);
        QCOMPARE(firstNumber("file-7").value(), 7.0);
        QCOMPARE(firstNumber("t = -7").value(), -7.0);
        QCOMPARE(firstNumber("1.250.000").value(), 1250000.0);
        QCOMPARE(firstNumber("0.5").value(), 0.5);
        QVERIFY(!firstNumber("none"));
        QVERIFY(!firstDate("32.13.2026"));
        QCOMPARE(firstDate("24/12/26"), firstDate("2026-12-24"));
    }
    void duplicates()
    {
        SortOptions o = opt(GroupBy::None, OrderBy::Original);
        const QStringList in = {"a", "b", "a", "B", "a"};
        QCOMPARE(sortLines(in, o).duplicates, 2);
        o.duplicates = Duplicates::Remove;
        const auto removed = sortLines(in, o);
        QCOMPARE(removed.lines, QStringList({"a", "b", "B"}));
        QCOMPARE(removed.removed, QList<int>({2, 4}));
        o.sameWhen = SameWhen::IgnoreCase;
        QCOMPARE(sortLines(in, o).lines, QStringList({"a", "b"}));
        o.duplicates = Duplicates::MoveToEnd;
        const auto moved = sortLines(in, o);
        QCOMPARE(moved.lines, QStringList({"a", "b", "a", "B", "a"}));
        QVERIFY(moved.groups.last().isDuplicates);
        QCOMPARE(moved.groups.last().count, 3);
        o.sameWhen = SameWhen::SameLink;
        o.duplicates = Duplicates::Remove;
        QCOMPARE(sortLines({"https://a.com/x?utm_source=1", "http://www.a.com/x/"}, o).lines.size(), 1);
    }
    void headersLookLikeBefore()
    {
        SortOptions o = opt(GroupBy::Prefix, OrderBy::Alphabet);
        o.prefixLength = 1;
        o.headers = true;
        o.duplicates = Duplicates::MoveToEnd;
        const QStringList once = {"======= [\"a\"] =======", "a1", "a2", "", "======= [\"b\"] =======", "b1", "", "======= [ DUPLICATES ] =======", "a1"};
        const auto r = sortLines({"b1", "a2", "a1", "a1"}, o);
        QCOMPARE(r.lines, once);
        QCOMPARE(r.origin, QList<int>({-1, 2, 1, -1, -1, 0, -1, -1, 3}));
        // sorting the result again changes nothing
        const auto again = sortLines(r.lines, o);
        QCOMPARE(again.lines, once);
        QCOMPARE(again.headersDropped, 3);
    }
    void emptyLinesAndSpaces()
    {
        SortOptions o = opt(GroupBy::None, OrderBy::Alphabet);
        const auto r = sortLines({"  b ", "", "   ", "a"}, o);
        QCOMPARE(r.lines, QStringList({"a", "b"}));
        QCOMPARE(r.emptyDropped, 2);
        o.trim = o.dropEmpty = false;
        QCOMPARE(sortLines({"  b ", "", "a"}, o).lines, QStringList({"", "a", "  b "}));
        QVERIFY(sortLines({}, o).lines.isEmpty());
        QVERIFY(sortLines({"", " "}, opt(GroupBy::Prefix, OrderBy::Number)).lines.isEmpty());
    }
    void randomIsRepeatable()
    {
        QStringList in;
        for (int i = 0; i < 50; ++i)
            in << QString::number(i);
        SortOptions o = opt(GroupBy::None, OrderBy::Random);
        o.seed = 7;
        const auto a = sortLines(in, o).lines;
        QVERIFY(a != in);
        QCOMPARE(sortLines(in, o).lines, a);
        o.seed = 8;
        QVERIFY(sortLines(in, o).lines != a);
    }
    void nothingIsLost()
    {
        QRandomGenerator rng(1);
        QStringList in;
        for (int i = 0; i < 3000; ++i)
            in << QString("%1 %2").arg(QChar('a' + rng.bounded(26))).arg(rng.bounded(500));
        for (int g = 0; g <= int(GroupBy::Same); ++g)
            for (int k = 0; k <= int(OrderBy::Random); ++k) {
                const auto r = sortLines(in, opt(GroupBy(g), OrderBy(k)));
                QStringList x = in, y = r.lines;
                x.sort();
                y.sort();
                QCOMPARE(y, x);
                for (int i = 0; i < r.lines.size(); ++i)
                    QCOMPARE(in[r.origin[i]], r.lines[i]);
            }
    }
    void manyGroupsAreFast()
    {
        // version 2.0 compared every line with every group
        QStringList in;
        QRandomGenerator rng(2);
        for (int i = 0; i < 200000; ++i)
            in << QString::number(rng.generate(), 36);
        QElapsedTimer t;
        t.start();
        const auto r = sortLines(in, opt(GroupBy::Prefix, OrderBy::Alphabet));
        qInfo("200000 lines, %d groups: %lld ms", int(r.groups.size()), t.elapsed());
        QCOMPARE(r.lines.size(), in.size());
        QVERIFY(t.elapsed() < 10000);
    }
    void manyLinesAreFast()
    {
        const QString letters = "абвгдеёжзиклмнопрстуabcdefghij -.0123456789";
        QStringList in;
        QRandomGenerator rng(3);
        for (int i = 0; i < 200000; ++i) {
            QString line = i % 2 ? "https://www.example.com/watch/" : "";
            for (int n = rng.bounded(5, 40); n > 0; --n)
                line += letters[rng.bounded(int(letters.size()))];
            in << line;
        }
        QElapsedTimer t;
        t.start();
        const auto r = sortLines(in, opt(GroupBy::None, OrderBy::Alphabet));
        qInfo("200000 long lines: %lld ms", t.elapsed());
        QCOMPARE(r.lines.size(), in.size());
        QVERIFY(t.elapsed() < 10000);
    }
};

QTEST_GUILESS_MAIN(TestSorter)
#include "tst_sorter.moc"
