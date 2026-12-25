// LoPHarp · CipherSort
#include "crypto/passwords.h"

#include <QSet>
#include <QtTest>

using namespace cs;

class TestPasswords : public QObject
{
    Q_OBJECT
private slots:
    void hasEveryChosenSet()
    {
        PasswordOptions o;
        o.length = 4;
        for (int i = 0; i < 300; ++i) {
            const QString p = generatePassword(o);
            QCOMPARE(p.size(), 4);
            int lower = 0, upper = 0, digit = 0, symbol = 0;
            for (const QChar c : p) {
                if (c.isLower()) ++lower;
                else if (c.isUpper()) ++upper;
                else if (c.isDigit()) ++digit;
                else ++symbol;
                QVERIFY(!QString("Il1|O0o").contains(c));
            }
            QCOMPARE(lower, 1);
            QCOMPARE(upper, 1);
            QCOMPARE(digit, 1);
            QCOMPARE(symbol, 1);
        }
    }
    void impossibleOptions()
    {
        PasswordOptions o;
        o.length = 3;
        QVERIFY(generatePassword(o).isEmpty());
        o = {};
        o.lower = o.upper = o.digits = o.symbols = false;
        QVERIFY(generatePassword(o).isEmpty());
    }
    void neverRepeats()
    {
        QSet<QString> seen;
        for (int i = 0; i < 1000; ++i)
            seen << generatePassword({});
        QCOMPARE(seen.size(), 1000);
    }
    void phraseHasWords()
    {
        const QString p = generatePhrase(6);
        QCOMPARE(p.count('-'), 5);
        QVERIFY(generatePhrase(6) != p);
        for (const QString &w : p.split('-'))
            QVERIFY(w.size() >= 3 && w == w.toLower());
    }
    void phraseIsRatedByWordsNotLetters()
    {
        const double bits = passwordBits(generatePhrase(5));
        QVERIFY2(bits > 45 && bits < 75, qPrintable(QString::number(bits)));
    }
    void weakOnesAreWeak_data()
    {
        QTest::addColumn<QString>("password");
        for (const char *p : {"", "1", "123456", "qwerty", "qwerty123", "password", "Password1", "aaaaaaaaaaaaaaaaaaaa",
                              "abcdefghijklmnop", "йцукен", "пароль", "пароль2026", "11112222"})
            QTest::newRow(p) << QString::fromUtf8(p);
    }
    void weakOnesAreWeak()
    {
        QFETCH(QString, password);
        QVERIFY2(passwordBits(password) < 28, qPrintable(QString::number(passwordBits(password))));
    }
    void randomOnesAreStrong()
    {
        for (int i = 0; i < 50; ++i)
            QVERIFY(passwordBits(generatePassword({})) > 75);
    }
    void longerIsNeverWeaker()
    {
        const QString p = "kV9#tRz!2mQx@Lw7";
        for (int i = 1; i < p.size(); ++i)
            QVERIFY(passwordBits(p.left(i + 1)) >= passwordBits(p.left(i)));
    }
    void costlierKeyTakesLonger()
    {
        QVERIFY(crackSeconds(50, KdfParams::strong()) > crackSeconds(50, KdfParams::fast()) * 3.9);
        QCOMPARE(crackSeconds(51, KdfParams::fast()), crackSeconds(50, KdfParams::fast()) * 2);
    }
};

QTEST_GUILESS_MAIN(TestPasswords)
#include "tst_passwords.moc"
