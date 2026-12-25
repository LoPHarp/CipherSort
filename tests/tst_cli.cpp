// LoPHarp · CipherSort
#include <QDir>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

class TestCli : public QObject
{
    Q_OBJECT
    QTemporaryDir m_dir;
    struct Answer { int code; QByteArray out, err; };

    Answer run(const QStringList &args, const QByteArray &input = {})
    {
        QProcess p;
        p.setWorkingDirectory(m_dir.path());
        p.start(CLI, args);
        p.write(input);
        p.closeWriteChannel();
        p.waitForFinished();
        return {p.exitCode(), p.readAllStandardOutput(), p.readAllStandardError()};
    }
    void write(const QString &name, const QByteArray &bytes)
    {
        QFile f(m_dir.filePath(name));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(bytes);
    }
    QByteArray read(const QString &name)
    {
        QFile f(m_dir.filePath(name));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

private slots:
    void encryptAndBack()
    {
        const QByteArray picture = QByteArray::fromHex("89504e470d0a1a0a00ff00ff") + QByteArray(100000, 'x');
        write("photo.png", picture);
        write("key", "any file");
        Answer a = run({"encrypt", "photo.png", "--level", "fast", "--key-file", "key", "--remove"}, "pass phrase\npass phrase\n");
        QCOMPARE(a.code, 0);
        QVERIFY(a.out.trimmed().endsWith("photo.png.csort"));
        QVERIFY(!QFile::exists(m_dir.filePath("photo.png")));

        a = run({"info", "photo.png.csort"});
        QVERIFY(a.out.contains("64 MiB, key file"));
        a = run({"decrypt", "photo.png.csort"}, "pass phrase\n");
        QCOMPARE(a.code, 1);
        QVERIFY(a.err.contains("key file"));
        a = run({"decrypt", "photo.png.csort", "--key-file", "key"}, "other\n");
        QCOMPARE(a.code, 1);
        QVERIFY(a.err.contains("wrong password"));
        a = run({"decrypt", "photo.png.csort", "--key-file", "key"}, "pass phrase\n");
        QCOMPARE(a.code, 0);
        QCOMPARE(read("photo.png"), picture);
    }
    void differentPasswords()
    {
        write("a.txt", "a");
        const Answer a = run({"encrypt", "a.txt"}, "one\ntwo\n");
        QCOMPARE(a.code, 2);
        QVERIFY(!QFile::exists(m_dir.filePath("a.txt.csort")));
    }
    void sortPipe()
    {
        Answer a = run({"sort", "--duplicates", "remove"}, "b\na\nb\n");
        QCOMPARE(a.code, 0);
        QCOMPARE(a.out, QByteArray("a\nb\n"));
        write("l.txt", "3 x\r\n10 y\r\n1 z\r\n");
        a = run({"sort", "l.txt", "--order", "number", "--descending", "--in-place"});
        QCOMPARE(a.code, 0);
        QCOMPARE(read("l.txt"), QByteArray("10 y\r\n3 x\r\n1 z\r\n"));
        a = run({"sort", "--group", "colour"}, "a\n");
        QCOMPARE(a.code, 2);
        QVERIFY(a.err.contains("prefix"));
    }
};

QTEST_MAIN(TestCli)
#include "tst_cli.moc"
