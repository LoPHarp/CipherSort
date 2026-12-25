// LoPHarp · CipherSort
#include "crypto/linecipher.h"

#include <QSet>
#include <QtTest>

using namespace cs;
static const KdfParams kCheap{1, 8 * 1024};

class TestLineCipher : public QObject
{
    Q_OBJECT
private slots:
    void hidesAndReveals()
    {
        const QStringList lines = {"https://example.com", QStringLiteral("пароль от почты"), "", "  spaces  "};
        QStringList hidden;
        QCOMPARE(hideLines(lines, "p", kCheap, &hidden), CryptoError::None);
        QCOMPARE(hidden.size(), lines.size());
        for (const QString &h : hidden) {
            QVERIFY(isHiddenLine(h));
            QVERIFY(!h.contains('\n') && !h.contains(' ') && !h.contains("example"));
        }
        QStringList back;
        QCOMPARE(revealLines(hidden, "p", &back), CryptoError::None);
        QCOMPARE(back, lines);
    }
    void equalLinesLookDifferent()
    {
        QStringList hidden;
        QCOMPARE(hideLines({"a", "a", "a"}, "p", kCheap, &hidden), CryptoError::None);
        QCOMPARE(QSet<QString>(hidden.begin(), hidden.end()).size(), 3);
    }
    void openLinesStayInPlace()
    {
        QStringList one, two, back;
        QCOMPARE(hideLines({"first"}, "p", kCheap, &one), CryptoError::None);
        QCOMPARE(hideLines({"second"}, "p", kCheap, &two), CryptoError::None);
        QCOMPARE(revealLines({"open", two[0], "  " + one[0] + "  ", "open too"}, "p", &back), CryptoError::None);
        QCOMPARE(back, QStringList({"open", "second", "first", "open too"}));
    }
    void failuresGiveNothing()
    {
        QStringList hidden, back;
        QCOMPARE(hideLines({"first", "second"}, "p", kCheap, &hidden), CryptoError::None);
        QCOMPARE(revealLines(hidden, "other", &back), CryptoError::WrongPassword);
        QVERIFY(back.isEmpty());
        QCOMPARE(revealLines({"nothing hidden"}, "p", &back), CryptoError::NotEncrypted);
        QCOMPARE(revealLines({hidden[0].left(60)}, "p", &back), CryptoError::Damaged);
        QCOMPARE(revealLines({"csort1$99999$999999999$" + hidden[0].section('$', 3)}, "p", &back), CryptoError::UnsafeParameters);
        QCOMPARE(hideLines({"a"}, "", kCheap, &hidden), CryptoError::EmptyPassword);
    }
};

QTEST_GUILESS_MAIN(TestLineCipher)
#include "tst_linecipher.moc"
