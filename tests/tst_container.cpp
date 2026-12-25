// LoPHarp · CipherSort
#include "crypto/container.h"

#include <QBuffer>
#include <QtTest>

using namespace cs;

static const KdfParams kCheap{1, 8 * 1024};

static QByteArray sealed(const QByteArray &plain, const QString &password, const QByteArray &digest = {},
                         const Metadata &meta = {}, FileKey *keyOut = nullptr)
{
    FileKey key;
    if (FileKey::create(password, digest, kCheap, &key) != CryptoError::None)
        return {};
    QBuffer in, out;
    in.setData(plain);
    in.open(QIODevice::ReadOnly);
    out.open(QIODevice::WriteOnly);
    if (seal(in, out, key, meta) != CryptoError::None)
        return {};
    if (keyOut)
        *keyOut = std::move(key);
    return out.data();
}

static CryptoError opened(const QByteArray &box, const QString &password, QByteArray *plain,
                          const QByteArray &digest = {}, Metadata *meta = nullptr)
{
    QBuffer in, out;
    in.setData(box);
    in.open(QIODevice::ReadOnly);
    out.open(QIODevice::WriteOnly);
    const CryptoError e = unseal(in, out, password, digest, meta);
    *plain = out.data();
    return e;
}

class TestContainer : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase() { QVERIFY(initCrypto()); }

    void roundTrip_data()
    {
        QTest::addColumn<int>("size");
        for (int size : {0, 1, 15, 65535, 65536, 65537, 131072, 400000})
            QTest::addRow("%d bytes", size) << size;
    }
    void roundTrip()
    {
        QFETCH(int, size);
        const QByteArray plain = size ? randomBytes(size) : QByteArray();
        const QByteArray box = sealed(plain, "correct horse");
        QVERIFY(looksEncrypted(box));
        QByteArray back;
        QCOMPARE(opened(box, "correct horse", &back), CryptoError::None);
        QCOMPARE(back, plain);
    }

    void metadataTravelsInside()
    {
        Metadata meta;
        meta.name = QStringLiteral("список.txt");
        meta.size = 3;
        meta.modifiedMs = 1766600000000;
        meta.isText = true;
        meta.encoding = "windows-1251";
        meta.lineEnd = "CRLF";
        const QByteArray box = sealed("abc", "p", {}, meta);
        QVERIFY(!box.contains(meta.name.toUtf8()));
        QVERIFY(!box.contains("1251"));
        QByteArray back;
        Metadata got;
        QCOMPARE(opened(box, "p", &back, {}, &got), CryptoError::None);
        QCOMPARE(got.name, meta.name);
        QCOMPARE(got.size, meta.size);
        QCOMPARE(got.modifiedMs, meta.modifiedMs);
        QCOMPARE(got.isText, true);
        QCOMPARE(got.encoding, meta.encoding);
        QCOMPARE(got.lineEnd, meta.lineEnd);
    }

    void samePlaintextNeverLooksTheSame()
    {
        const QByteArray a = sealed("the same text", "p");
        const QByteArray b = sealed("the same text", "p");
        QCOMPARE(a.size(), b.size());
        QVERIFY(a.mid(40) != b.mid(40));
    }

    void sameKeyTwiceStillDiffers()
    {
        FileKey key;
        const QByteArray a = sealed("the same text", "p", {}, {}, &key);
        QBuffer in, out;
        in.setData("the same text");
        in.open(QIODevice::ReadOnly);
        out.open(QIODevice::WriteOnly);
        QCOMPARE(seal(in, out, key, {}), CryptoError::None);
        QVERIFY(out.data().right(30) != a.right(30));
        QByteArray back;
        QCOMPARE(opened(out.data(), "p", &back), CryptoError::None);
        QCOMPARE(back, QByteArray("the same text"));
    }

    void wrongPasswordIsNamed()
    {
        const QByteArray box = sealed("secret", "right");
        QByteArray back;
        QCOMPARE(opened(box, "wrong", &back), CryptoError::WrongPassword);
        QVERIFY(back.isEmpty());
        QCOMPARE(opened(box, "", &back), CryptoError::EmptyPassword);
    }

    void cyrillicPasswordInBothForms()
    {
        const QString composed = QStringLiteral("йод");
        const QString decomposed = composed.normalized(QString::NormalizationForm_D);
        QVERIFY(composed != decomposed);
        const QByteArray box = sealed("text", composed);
        QByteArray back;
        QCOMPARE(opened(box, decomposed, &back), CryptoError::None);
    }

    void keyFileIsASecondSecret()
    {
        QBuffer file;
        file.setData("any picture");
        file.open(QIODevice::ReadOnly);
        QByteArray digest;
        QCOMPARE(keyFileDigest(file, &digest), CryptoError::None);
        QCOMPARE(digest.size(), 32);

        const QByteArray box = sealed("text", "p", digest);
        QByteArray back;
        QCOMPARE(opened(box, "p", &back, digest), CryptoError::None);
        QCOMPARE(opened(box, "p", &back), CryptoError::NeedsKeyFile);
        QCOMPARE(opened(box, "p", &back, QByteArray(32, 'x')), CryptoError::WrongPassword);
    }

    void emptyKeyFileIsRefused()
    {
        QBuffer file;
        file.open(QIODevice::ReadOnly);
        QByteArray digest;
        QCOMPARE(keyFileDigest(file, &digest), CryptoError::ReadFailed);
    }

    void everyFlippedByteIsNoticed()
    {
        const QByteArray box = sealed("a short line", "p");
        for (int i = 0; i < box.size(); ++i) {
            QByteArray bad = box;
            bad[i] = char(bad[i] ^ 0x01);
            QByteArray back;
            const CryptoError e = opened(bad, "p", &back);
            QVERIFY2(e != CryptoError::None, qPrintable(QString("byte %1").arg(i)));
            QVERIFY(back.isEmpty());
        }
    }

    void damageInTheBodyIsNotCalledAWrongPassword()
    {
        QByteArray box = sealed(QByteArray(1000, 'a'), "p");
        box[box.size() - 200] = char(box[box.size() - 200] ^ 0x40);
        QByteArray back;
        QCOMPARE(opened(box, "p", &back), CryptoError::Damaged);
    }

    void cutFileIsNoticedAtEveryLength()
    {
        const QByteArray box = sealed(QByteArray(70000, 'a'), "p");
        for (int keep : {0, 7, 40, 79, 80, 200, 65536, 65750, int(box.size()) - 1}) {
            QByteArray back;
            const CryptoError e = opened(box.left(keep), "p", &back);
            QVERIFY2(e == CryptoError::Truncated || e == CryptoError::Damaged || e == CryptoError::NotEncrypted,
                     qPrintable(QString("%1 bytes: %2").arg(keep).arg(int(e))));
        }
    }

    void cutExactlyBetweenChunksIsNoticed()
    {
        const QByteArray box = sealed(QByteArray(65536 * 2, 'a'), "p");
        QByteArray back;
        QCOMPARE(opened(box.left(box.size() - (65536 + 17)), "p", &back), CryptoError::Truncated);
    }

    void swappedChunksAreNoticed()
    {
        const QByteArray plain = QByteArray(65536, 'a') + QByteArray(65536, 'b') + "end";
        const QByteArray box = sealed(plain, "p");
        const int chunk = 65536 + 17;
        const int body = int(box.size()) - chunk * 2 - (3 + 17);
        QByteArray bad = box.left(body) + box.mid(body + chunk, chunk) + box.mid(body, chunk) + box.mid(body + 2 * chunk);
        QCOMPARE(bad.size(), box.size());
        QByteArray back;
        QCOMPARE(opened(bad, "p", &back), CryptoError::Damaged);
    }

    void extraBytesAtTheEndAreNoticed()
    {
        QByteArray back;
        QCOMPARE(opened(sealed("abc", "p") + "tail", "p", &back), CryptoError::Damaged);
    }

    void hostileParametersAreRefusedBeforeUse()
    {
        QByteArray box = sealed("abc", "p");
        for (int i = 16; i < 20; ++i)
            box[i] = char(0xff); // 4 TiB of memory
        QByteArray back;
        QCOMPARE(opened(box, "p", &back), CryptoError::UnsafeParameters);
        QVERIFY(!KdfParams({0, 65536}).isSafe());
        QVERIFY(!KdfParams({1000, 65536}).isSafe());
        QVERIFY(KdfParams::fast().isSafe() && KdfParams::strong().isSafe() && KdfParams::maximum().isSafe());
    }

    void foreignAndFutureFiles()
    {
        QByteArray back;
        QCOMPARE(opened("just a text file, nothing to see here", "p", &back), CryptoError::NotEncrypted);
        QByteArray box = sealed("abc", "p");
        box[8] = 9;
        QCOMPARE(opened(box, "p", &back), CryptoError::NewerVersion);
    }

    void cancelStopsTheWork()
    {
        FileKey key;
        QCOMPARE(FileKey::create("p", {}, kCheap, &key), CryptoError::None);
        QBuffer in, out;
        in.setData(QByteArray(65536 * 10, 'a'));
        in.open(QIODevice::ReadOnly);
        out.open(QIODevice::WriteOnly);
        int calls = 0;
        const auto stopAtThird = [&](qint64, qint64) { return ++calls < 3; };
        QCOMPARE(seal(in, out, key, {}, stopAtThird), CryptoError::Cancelled);
        QCOMPARE(calls, 3);
    }

    void progressReachesTheEnd()
    {
        FileKey key;
        QCOMPARE(FileKey::create("p", {}, kCheap, &key), CryptoError::None);
        QBuffer in, out;
        in.setData(QByteArray(200000, 'a'));
        in.open(QIODevice::ReadOnly);
        out.open(QIODevice::WriteOnly);
        qint64 last = 0, all = 0;
        QCOMPARE(seal(in, out, key, {}, [&](qint64 d, qint64 t) { last = d; all = t; return true; }), CryptoError::None);
        QCOMPARE(last, 200000);
        QCOMPARE(all, 200000);
    }

    void armorSurvivesAMessenger()
    {
        const QByteArray box = sealed("hello", "p");
        QByteArray text = toArmor(box);
        QVERIFY(looksArmored(text));
        for (const QByteArray &line : text.split('\n'))
            QVERIFY(line.size() <= 72);
        QCOMPARE(fromArmor(text), box);
        text.replace("\n", "\r\n   ");
        QCOMPARE(fromArmor("Привет, держи:\n" + text + "\nпока"), box);
        QVERIFY(fromArmor("nothing").isEmpty());
        QVERIFY(!looksArmored("nothing"));
    }
};

QTEST_GUILESS_MAIN(TestContainer)
#include "tst_container.moc"
