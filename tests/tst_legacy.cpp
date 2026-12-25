// LoPHarp · CipherSort
#include "crypto/legacy.h"

#include <QFile>
#include <QtTest>

using namespace cs;

// The writers below are the encryption code of versions 1.0 and 2.0, kept
// only to prove that their files still open.
static QByteArray xorAll(QByteArray d, const QByteArray &key)
{
    for (int i = 0; i < d.size(); ++i)
        d[i] = char(d[i] ^ key[i % key.size()]);
    return d;
}
static QByteArray writeV1(const QByteArray &plain, const QByteArray &key) { return xorAll("CHECK_PASS_OK" + plain, key); }
static QByteArray writeV2Xor(const QByteArray &plain, const QByteArray &key) { return xorAll("CPSORTX", key) + xorAll(plain, key); }

class TestLegacy : public QObject
{
    Q_OBJECT
private slots:
    void opensV1()
    {
        const LegacyResult r = openLegacy(writeV1("line one\nline two\n", "qwerty"), "qwerty");
        QCOMPARE(r.kind, LegacyKind::V1Xor);
        QCOMPARE(r.plain, QByteArray("line one\nline two\n"));
    }
    void opensV2Xor()
    {
        const LegacyResult r = openLegacy(writeV2Xor("line one\nline two\n", "a longer password"), "a longer password");
        QCOMPARE(r.kind, LegacyKind::V2Xor);
        QCOMPARE(r.plain, QByteArray("line one\nline two\n"));
    }
    void opensRealFilesOfVersion2()
    {
        // written by the 2.0 FileCipher.cpp itself
        QFile rc4(QFINDTESTDATA("data/v2-rc4.bin")), xorFile(QFINDTESTDATA("data/v2-xor.bin")), plain(QFINDTESTDATA("data/plain.txt"));
        QVERIFY(rc4.open(QIODevice::ReadOnly) && xorFile.open(QIODevice::ReadOnly) && plain.open(QIODevice::ReadOnly));
        const QByteArray expected = plain.readAll();
        const LegacyResult a = openLegacy(rc4.readAll(), "demo-password");
        QCOMPARE(a.kind, LegacyKind::V2Rc4);
        QCOMPARE(a.plain, expected);
        const LegacyResult b = openLegacy(xorFile.readAll(), "demo-password");
        QCOMPARE(b.kind, LegacyKind::V2Xor);
        QCOMPARE(b.plain, expected);
    }
    void wrongPasswordAndForeignFiles()
    {
        QCOMPARE(openLegacy(writeV2Xor("text", "right"), "wrong").kind, LegacyKind::None);
        QCOMPARE(openLegacy(writeV2Xor("text", "right"), "").kind, LegacyKind::None);
        QCOMPARE(openLegacy("", "p").kind, LegacyKind::None);
        QCOMPARE(openLegacy("CPS", "p").kind, LegacyKind::None);
    }
    void guessesOldFiles()
    {
        QVERIFY(maybeLegacy(writeV2Xor("some ordinary text of a list", "password"), "list.txt"));
        QVERIFY(maybeLegacy("whatever", "Crypted_list.txt"));
        QVERIFY(!maybeLegacy("plain text\r\n\twith tabs", "list.txt"));
        QVERIFY(!maybeLegacy(QString("обычный русский текст").toUtf8(), "list.txt"));
    }
    void leakIsKnown()
    {
        QCOMPARE(leakedPasswordBytes(LegacyKind::V1Xor), 13);
        QCOMPARE(leakedPasswordBytes(LegacyKind::V2Rc4), 7);
    }
};

QTEST_GUILESS_MAIN(TestLegacy)
#include "tst_legacy.moc"
