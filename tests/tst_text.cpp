// LoPHarp · CipherSort
#include "text/links.h"
#include "text/textfile.h"

#include <QtTest>

using namespace cs;

class TestText : public QObject
{
    Q_OBJECT
private slots:
    void bytesComeBackTheSame_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::addColumn<QString>("encoding");
        QTest::addColumn<int>("lines");
        QTest::newRow("empty") << QByteArray() << "UTF-8" << 0;
        QTest::newRow("one line") << QByteArray("abc") << "UTF-8" << 1;
        QTest::newRow("last line ends") << QByteArray("a\nb\n") << "UTF-8" << 2;
        QTest::newRow("last line open") << QByteArray("a\nb") << "UTF-8" << 2;
        QTest::newRow("windows ends") << QByteArray("a\r\nb\r\n") << "UTF-8" << 2;
        QTest::newRow("old mac ends") << QByteArray("a\rb\r") << "UTF-8" << 2;
        QTest::newRow("empty lines") << QByteArray("\n\n\na\n\n") << "UTF-8" << 5;
        QTest::newRow("only a break") << QByteArray("\n") << "UTF-8" << 1;
        QTest::newRow("cyrillic") << QByteArray("список\nпокупок\n") << "UTF-8" << 2;
        QTest::newRow("bom") << QByteArray("\xEF\xBB\xBF" "a\nb\n") << "UTF-8 BOM" << 2;
        QTest::newRow("utf-16 le") << QByteArray("\xFF\xFE" "a\0\n\0" "\x31\x04\n\0", 10) << "UTF-16 LE" << 2;
        QTest::newRow("utf-16 be") << QByteArray("\xFE\xFF" "\0a\0\n\x04\x31\0\n", 10) << "UTF-16 BE" << 2;
        QTest::newRow("1251") << QByteArray("\xEF\xF0\xE8\xE2\xE5\xF2 \xB8\xBF\xBA\xB9\n") << "Windows-1251" << 1;
    }
    void bytesComeBackTheSame()
    {
        QFETCH(QByteArray, bytes);
        QFETCH(QString, encoding);
        QFETCH(int, lines);
        QVERIFY(!looksBinary(bytes));
        const TextData t = decodeText(bytes);
        QCOMPARE(t.format.encoding, encoding);
        QCOMPARE(t.lines.size(), lines);
        QCOMPARE(encodeText(t.lines, t.format), bytes);
    }
    void reads1251()
    {
        QCOMPARE(decodeText("\xEF\xF0\xE8\xE2\xE5\xF2 \xB8\xBF\xBA\xB9").lines.first(), QStringLiteral("привет ёїє№"));
    }
    void saysWhenLettersAreLost()
    {
        TextFormat f;
        f.encoding = "Windows-1251";
        bool lossy = false;
        QCOMPARE(encodeText({QStringLiteral("αβ ок")}, f, &lossy), QByteArray("?? \xEE\xEA\n"));
        QVERIFY(lossy);
        encodeText({QStringLiteral("ок")}, f, &lossy);
        QVERIFY(!lossy);
    }
    void binaryIsRecognised()
    {
        QVERIFY(looksBinary(QByteArray("PK\x03\x04\0\0", 6)));
    }

    void findsLinks_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QStringList>("urls");
        QTest::newRow("plain") << "https://example.com/a?b=1" << QStringList{"https://example.com/a?b=1"};
        QTest::newRow("in a sentence") << "See (https://example.com/a), ok." << QStringList{"https://example.com/a"};
        QTest::newRow("bracket inside") << "https://en.wikipedia.org/wiki/C_(language)" << QStringList{"https://en.wikipedia.org/wiki/C_(language)"};
        QTest::newRow("www") << "www.example.com" << QStringList{"https://www.example.com"};
        QTest::newRow("bare") << QStringLiteral("канал t.me/novosti и github.com") << QStringList{"https://t.me/novosti", "https://github.com"};
        QTest::newRow("several") << "http://a.com http://b.com" << QStringList{"http://a.com", "http://b.com"};
        QTest::newRow("e-mail is not a link") << "me@example.com" << QStringList{};
        QTest::newRow("file is not a link") << "main.cpp readme.md 3.14 v1.2.3" << QStringList{};
        QTest::newRow("other schemes") << "javascript:alert(1) file:///etc/passwd --help" << QStringList{};
        QTest::newRow("local") << "http://localhost:8080/x" << QStringList{"http://localhost:8080/x"};
    }
    void findsLinks()
    {
        QFETCH(QString, line);
        QFETCH(QStringList, urls);
        QStringList got;
        for (const Link &l : findLinks(line)) {
            got << l.url;
            QVERIFY(l.start >= 0 && l.start + l.length <= line.size());
        }
        QCOMPARE(got, urls);
    }
    void namesTheSite()
    {
        QCOMPARE(siteOf("look: HTTPS://WWW.GitHub.com/LoPHarp"), QString("github.com"));
        QCOMPARE(siteOf("no link"), QString());
    }
    void samePageSameText()
    {
        const QString a = canonicalLink("https://www.Example.com/page/?utm_source=x&id=5&fbclid=zz#top");
        QCOMPARE(a, QString("example.com/page?id=5"));
        QCOMPARE(canonicalLink("http://example.com/page?id=5"), a);
        QVERIFY(canonicalLink("http://example.com/page?id=6") != a);
        QVERIFY(canonicalLink("http://example.com:8080/page?id=5") != a);
        QCOMPARE(withoutTracking("https://example.com/p?utm_source=x&id=5#part"), QString("https://example.com/p?id=5#part"));
        const QString video = canonicalLink("https://www.youtube.com/watch?v=dQw4w9WgXcQ");
        QCOMPARE(canonicalLink("https://youtu.be/dQw4w9WgXcQ?si=abc"), video);
        QCOMPARE(canonicalLink("https://m.youtube.com/watch?v=dQw4w9WgXcQ&feature=share&t=10"), video);
        QVERIFY(canonicalLink("https://youtu.be/9bZkp7q19f0") != video);
        QCOMPARE(withoutTracking("https://www.youtube.com/watch?v=dQw4w9WgXcQ&feature=share"), QString("https://www.youtube.com/watch?v=dQw4w9WgXcQ"));
        QCOMPARE(withoutTracking("https://example.com/p?utm_source=x"), QString("https://example.com/p"));
    }
};

QTEST_GUILESS_MAIN(TestText)
#include "tst_text.moc"
