// LoPHarp · CipherSort
#include "text/edits.h"

#include <QtTest>

using namespace cs;
using L = QStringList;

class TestEdits : public QObject
{
    Q_OBJECT
private slots:
    void edits_data()
    {
        QTest::addColumn<int>("edit");
        QTest::addColumn<L>("in");
        QTest::addColumn<QString>("a");
        QTest::addColumn<QString>("b");
        QTest::addColumn<L>("out");
        const auto row = [](const char *name, Edit e, const L &in, const QString &a, const QString &b, const L &out) {
            QTest::newRow(name) << int(e) << in << a << b << out;
        };
        row("trim", Edit::Trim, {" a ", "\tb"}, "", "", {"a", "b"});
        row("collapse", Edit::CollapseSpaces, {"a   b  "}, "", "", {"a b"});
        row("empty", Edit::RemoveEmpty, {"a", "", "  ", "b"}, "", "", {"a", "b"});
        row("lower", Edit::Lower, {"ПРИВЕТ ABC"}, "", "", {"привет abc"});
        row("upper", Edit::Upper, {"їжак"}, "", "", {"ЇЖАК"});
        row("sentence", Edit::Sentence, {"«ПРИВЕТ, МИР»"}, "", "", {"«Привет, мир»"});
        row("reverse", Edit::Reverse, {"1", "2", "3"}, "", "", {"3", "2", "1"});
        row("number", Edit::Number, {"a", "b"}, "", "", {"1. a", "2. b"});
        row("around", Edit::Around, {"a"}, "<", ">", {"<a>"});
        row("cut around", Edit::CutAround, {"<a>", "b"}, "<", ">", {"a", "b"});
        row("split", Edit::SplitBy, {"a, b,c", "d"}, ",", "", {"a", "b", "c", "d"});
        row("split by nothing", Edit::SplitBy, {"a,b"}, "", "", {"a,b"});
        row("join", Edit::JoinWith, {"a", "b"}, ", ", "", {"a, b"});
        row("join nothing", Edit::JoinWith, {}, ", ", "", {});
        row("links", Edit::KeepLinks, {"see https://a.com and b.org", "none"}, "", "", {"https://a.com", "https://b.org"});
        row("emails", Edit::KeepEmails, {"to: a.b@example.com, c@example.org"}, "", "", {"a.b@example.com", "c@example.org"});
        row("phones", Edit::KeepPhones, {"+357 97 000-000 or 12345"}, "", "", {"+35797000000"});
        row("numbers", Edit::KeepNumbers, {"a1 -5 and 2,5"}, "", "", {"-5", "2,5"});
        row("clean links", Edit::CleanLinks, {"x https://a.com/?utm_source=1&id=2 y"}, "", "", {"x https://a.com/?id=2 y"});
        row("pdf", Edit::PdfRepair, {"This sen-", "tence is", "broken.", "New one"}, "", "", {"This sentence is broken.", "New one"});
    }
    void edits()
    {
        QFETCH(int, edit);
        QFETCH(L, in);
        QFETCH(QString, a);
        QFETCH(QString, b);
        QFETCH(L, out);
        const EditResult r = applyEdit(Edit(edit), in, a, b);
        QCOMPARE(r.lines, out);
        QCOMPARE(r.origin.size(), r.lines.size());
        for (const int o : r.origin)
            QVERIFY(o >= 0 && o < in.size());
    }
    void search()
    {
        const L lines = {"Cat cat", "concat", "кот Кот"};
        SearchOptions o;
        o.text = "cat";
        QCOMPARE(findAll(lines, o).size(), 3);
        o.matchCase = true;
        QCOMPARE(findAll(lines, o).size(), 2);
        o.wholeWord = true;
        QCOMPARE(findAll(lines, o).size(), 1);
        QCOMPARE(findAll(lines, o)[0].start, 4);
        o = {};
        o.text = "КОТ";
        QCOMPARE(findAll(lines, o).size(), 2);
        o.text = ".";
        QCOMPARE(findAll(lines, o).size(), 0);
    }
    void brokenPatternIsExplained()
    {
        SearchOptions o;
        o.text = "(";
        o.pattern = true;
        QString error;
        QVERIFY(findAll({"("}, o, &error).isEmpty());
        QVERIFY(!error.isEmpty());
        int n = 5;
        QCOMPARE(replaceAll({"("}, o, "x", &n), L{"("});
        QCOMPARE(n, 0);
    }
    void replace()
    {
        SearchOptions o;
        o.text = "a.b";
        int n = 0;
        QCOMPARE(replaceAll({"a.b axb a.b"}, o, "\\1", &n), L{"\\1 axb \\1"});
        QCOMPARE(n, 2);
        o.text = "(\\d+)-(\\d+)";
        o.pattern = true;
        QCOMPARE(replaceAll({"10-20"}, o, "\\2:\\1", &n), L{"20:10"});
        QCOMPARE(n, 1);
    }
    void stats()
    {
        const ListStats s = statsOf({"a", "a", "", "https://a.com", "csort1$x"});
        QCOMPARE(s.lines, 5);
        QCOMPARE(s.empty, 1);
        QCOMPARE(s.unique, 3);
        QCOMPARE(s.links, 1);
        QCOMPARE(s.hidden, 1);
    }
};

QTEST_GUILESS_MAIN(TestEdits)
#include "tst_edits.moc"
