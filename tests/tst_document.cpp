// LoPHarp · CipherSort
#include "model/document.h"
#include "crypto/files.h"
#include "tools/batch.h"
#include "tools/browsers.h"
#include "tools/sorttool.h"
#include "translator.h"

#include <QDirIterator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

static void write(const QString &path, const QByteArray &bytes)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(bytes);
}
static QByteArray read(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<cannot read>");
}
static int lastProblem(const QSignalSpy &spy)
{
    return spy.isEmpty() ? -1 : spy.last().first().toInt();
}

class TestDocument : public QObject
{
    Q_OBJECT
private slots:
    void fileStaysUntouchedUntilSaved()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("list.txt");
        write(path, "b\r\na\r\n");
        Document d;
        QCOMPARE(d.load(path), Document::NoProblem);
        QCOMPARE(d.lineEnd(), QString("CRLF"));
        QVERIFY(!d.isModified());
        d.setLine(0, "bb");
        QVERIFY(d.isModified());
        QCOMPARE(read(path), QByteArray("b\r\na\r\n"));
        d.save();
        QVERIFY(!d.isModified());
        QCOMPARE(read(path), QByteArray("bb\r\na\r\n"));
        d.undo();
        QVERIFY(d.isModified());
        d.redo();
        QVERIFY(!d.isModified());
    }

    void editingLikeInATextEditor()
    {
        Document d;
        d.newFile({"one", "two", "three"});
        QSignalSpy caret(&d, &Document::editPlaced);
        d.splitLine(1, 1);
        QCOMPARE(d.lines(), QStringList({"one", "t", "wo", "three"}));
        QCOMPARE(caret.last(), QVariantList({2, 0}));
        d.joinWithPrevious(2);
        QCOMPARE(d.lines(), QStringList({"one", "two", "three"}));
        QCOMPARE(caret.last(), QVariantList({1, 1}));
        QCOMPARE(d.insertText(1, "x\ny\n"), 2);
        QCOMPARE(d.lines(), QStringList({"one", "x", "y", "two", "three"}));
        QCOMPARE(d.model()->selectedLines(), QList<int>({1, 2}));
        d.moveSelected(2);
        QCOMPARE(d.lines(), QStringList({"one", "two", "three", "x", "y"}));
        d.moveSelected(-100);
        QCOMPARE(d.lines(), QStringList({"x", "y", "one", "two", "three"}));
        d.removeSelected();
        QCOMPARE(d.lines(), QStringList({"one", "two", "three"}));
        d.model()->selectLines({0, 2});
        QCOMPARE(d.selectedText(), QString("one\nthree"));
        d.removeSelected();
        QCOMPARE(d.lines(), QStringList({"two"}));
        QCOMPARE(d.model()->rowCount(), 1);
        while (d.canUndo())
            d.undo();
        QCOMPARE(d.lines(), QStringList({"one", "two", "three"}));
        while (d.canRedo())
            d.redo();
        QCOMPARE(d.lines(), QStringList({"two"}));
        d.goTo(1);
        QCOMPARE(d.lines(), QStringList({"one", "t", "wo", "three"}));
        QCOMPARE(d.model()->lines(), d.lines());
    }

    void randomEditsCanAllBeUndone()
    {
        QRandomGenerator rng(5);
        Document d;
        QStringList start;
        for (int i = 0; i < 40; ++i)
            start << QString::number(rng.bounded(30));
        d.newFile(start);
        QList<QStringList> states{d.lines()};
        for (int i = 0; i < 250; ++i) {
            const int n = int(d.lines().size());
            const int line = rng.bounded(std::max(1, n));
            const int before = d.position();
            switch (rng.bounded(7)) {
            case 0: d.setLine(line, QString::number(rng.bounded(1000))); break;
            case 1: d.splitLine(line, 1); break;
            case 2: d.joinWithPrevious(line); break;
            case 3: d.insertText(line, "p\nq"); break;
            case 4: d.model()->selectLines({line, std::min(line + 1, n - 1)}); d.removeSelected(); break;
            case 5: d.model()->selectLines({line}); d.moveSelected(rng.bounded(9) - 4); break;
            case 6: d.applySort(cs::sortLines(d.lines(), {}), false); break;
            }
            if (d.position() == before)
                states.last() = d.lines(); // typing joined the last step, or nothing happened
            else
                states << d.lines();
            QCOMPARE(d.model()->lines(), d.lines());
            QCOMPARE(d.model()->rowCount(), int(d.lines().size()));
        }
        QCOMPARE(d.steps().size(), states.size());
        for (int i = int(states.size()) - 1; i >= 0; --i) {
            d.goTo(i);
            QCOMPARE(d.lines(), states[i]);
        }
        d.goTo(int(states.size()) - 1);
        QCOMPARE(d.lines(), states.last());
    }

    void protectLockUnlockSave()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("secrets.txt");
        write(path, "one\ntwo\n");
        Document d;
        QCOMPARE(d.load(path), Document::NoProblem);
        QSignalSpy locked(&d, &Document::locked), unlocked(&d, &Document::unlocked), failed(&d, &Document::failed), saved(&d, &Document::saved);
        QCOMPARE(d.protectedPath(), path + ".csort");
        d.protect("pass", {}, 0, d.protectedPath(), true);
        QVERIFY(d.isBusy());
        QVERIFY(locked.wait(20000));
        QCOMPARE(d.state(), Document::Locked);
        QVERIFY(!QFile::exists(path)); // the open original is gone
        QVERIFY(!read(path + ".csort").contains("one"));
        QVERIFY(d.lines().isEmpty());
        QVERIFY(d.model()->isCipher());
        QVERIFY(d.model()->rowCount() > 0);

        d.unlock("wrong", {});
        QVERIFY(failed.wait(20000));
        QCOMPARE(lastProblem(failed), int(Document::WrongPassword));
        QCOMPARE(d.state(), Document::Locked);

        d.unlock("pass", {});
        QVERIFY(unlocked.wait(20000));
        QCOMPARE(d.lines(), QStringList({"one", "two"}));
        QVERIFY(!d.isModified());

        d.setLine(0, "changed");
        d.save();
        QVERIFY(saved.wait(20000));
        QVERIFY(!d.isModified());
        QVERIFY(!read(path + ".csort").contains("changed"));
        d.lock();
        QCOMPARE(d.state(), Document::Locked);
        QVERIFY(!d.canUndo() && d.steps().isEmpty()); // no way back to the text without the password
        d.unlock("pass", {});
        QVERIFY(unlocked.wait(20000));
        QCOMPARE(d.lines(), QStringList({"changed", "two"}));
        d.saveOpenCopy(dir.filePath("open.txt"));
        QCOMPARE(read(dir.filePath("open.txt")), QByteArray("changed\ntwo\n"));
    }

    void keyFile()
    {
        QTemporaryDir dir;
        const QString key = dir.filePath("photo.jpg"), path = dir.filePath("a.txt");
        write(key, "not really a photo");
        write(path, "x\n");
        Document d;
        d.load(path);
        QSignalSpy locked(&d, &Document::locked), unlocked(&d, &Document::unlocked), failed(&d, &Document::failed);
        d.protect("p", key, 0, d.protectedPath(), false);
        QVERIFY(locked.wait(20000));
        QVERIFY(QFile::exists(path)); // was not asked to remove it
        QVERIFY(d.needsKeyFile());
        d.unlock("p", {});
        QVERIFY(failed.wait(20000));
        QCOMPARE(lastProblem(failed), int(Document::NeedsKeyFile));
        d.unlock("p", dir.filePath("missing"));
        QVERIFY(failed.wait(20000));
        QCOMPARE(lastProblem(failed), int(Document::KeyFileUnreadable));
        d.unlock("p", key);
        QVERIFY(unlocked.wait(20000));
    }

    void oldFilesOpenAndAskBeforeSaving()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("list.txt");
        QVERIFY(QFile::copy(QFINDTESTDATA("data/v2-rc4.bin"), path));
        const QByteArray before = read(path);
        Document d;
        QCOMPARE(d.load(path), Document::NoProblem);
        QCOMPARE(d.state(), Document::Locked);
        QVERIFY(d.isOldFormat());
        QSignalSpy old(&d, &Document::oldFormatOpened), failed(&d, &Document::failed);
        d.unlock("nope", {});
        QCOMPARE(lastProblem(failed), int(Document::WrongPassword));
        d.unlock("demo-password", {});
        QCOMPARE(old.size(), 1);
        QCOMPARE(old.first().first().toInt(), 7);
        QCOMPARE(d.lines().size(), 5);
        QCOMPARE(d.state(), Document::Plain);
        d.save();
        QCOMPARE(lastProblem(failed), int(Document::WouldExpose));
        QCOMPARE(read(path), before);
        QSignalSpy locked(&d, &Document::locked);
        d.protect("new", {}, 0, d.protectedPath(), true);
        QVERIFY(locked.wait(20000));
        QVERIFY(!QFile::exists(path));
    }

    void outsideChangesAreNotOverwritten()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("a.txt");
        write(path, "one\n");
        Document d;
        d.load(path);
        d.setLine(0, "mine");
        write(path, "somebody else\n");
        QSignalSpy failed(&d, &Document::failed);
        d.save();
        QCOMPARE(lastProblem(failed), int(Document::ChangedOutside));
        QCOMPARE(read(path), QByteArray("somebody else\n"));
        d.save(true);
        QCOMPARE(read(path), QByteArray("mine\n"));
    }

    void failuresAreNamed()
    {
        QTemporaryDir dir;
        write(dir.filePath("bin"), QByteArray("\x7f" "ELF\0\0\0\1", 8));
        write(dir.filePath("cut.csort"), read(QFINDTESTDATA("data/sample.csort")).left(60));
        Document d;
        QCOMPARE(d.load(dir.filePath("missing")), Document::CannotRead);
        QCOMPARE(d.load(dir.path()), Document::CannotRead);
        QCOMPARE(d.load(dir.filePath("cut.csort")), Document::Truncated);
        Document b;
        const auto p = b.load(dir.filePath("bin"));
        QVERIFY(p == Document::IsBinary || b.isOldFormat());
    }

    void hiddenLines()
    {
        Document d;
        d.newFile({"open", "secret", "open 2"});
        d.model()->selectLines({1});
        QSignalSpy busy(&d, &Document::busyChanged), failed(&d, &Document::failed);
        d.hideSelected("p");
        QTRY_VERIFY_WITH_TIMEOUT(!d.isBusy(), 20000);
        QVERIFY(d.lines()[1].startsWith("csort1$"));
        QCOMPARE(d.lines()[0], QString("open"));
        d.revealHidden("wrong");
        QTRY_VERIFY_WITH_TIMEOUT(!d.isBusy(), 20000);
        QCOMPARE(lastProblem(failed), int(Document::WrongPassword));
        d.revealHidden("p");
        QTRY_VERIFY_WITH_TIMEOUT(!d.isBusy(), 20000);
        QCOMPARE(d.lines(), QStringList({"open", "secret", "open 2"}));
    }

    void sortingTheSelectionOnly()
    {
        Document d;
        d.newFile({"z", "c", "b", "a", "y"});
        SortTool tool;
        tool.setDocument(&d);
        d.model()->selectLines({1, 2, 3});
        tool.setOnlySelected(true);
        tool.apply();
        QCOMPARE(d.lines(), QStringList({"z", "a", "b", "c", "y"}));
        QCOMPARE(d.model()->data(d.model()->index(1), LineModel::FromRole).toInt(), 3);
        QCOMPARE(tool.after(), 3);
        d.undo();
        QCOMPARE(d.lines(), QStringList({"z", "c", "b", "a", "y"}));
    }

    void previewTellsTheTruth()
    {
        Document d;
        QStringList lines;
        for (int i = 0; i < 5000; ++i)
            lines << QString("%1 line").arg(i % 700);
        d.newFile(lines);
        SortTool tool;
        tool.setDocument(&d);
        tool.setDuplicates(int(cs::Duplicates::Remove));
        QTRY_COMPARE(tool.after(), 700);
        QCOMPARE(tool.before(), 5000);
        QCOMPARE(tool.duplicateCount(), 4300);
        QVERIFY(tool.changes());
        QVERIFY(!tool.strands().empty() && tool.strands().size() < 200);
        QCOMPARE(d.lines(), lines); // only a preview
    }

    void filterAndSelection()
    {
        Document d;
        d.newFile({"apple", "berry", "apricot", "cherry"});
        LineModel *m = d.model();
        cs::SearchOptions o;
        o.text = "ap";
        m->setMatches(cs::findAll(d.lines(), o), true);
        QCOMPARE(m->rowCount(), 2);
        QCOMPARE(m->lineAt(1), 2);
        QCOMPARE(m->rowOf(1), -1);
        m->selectAll();
        QCOMPARE(m->selectedLines(), QList<int>({0, 2}));
        m->setMatches({}, false);
        QCOMPARE(m->rowCount(), 4);
        m->click(0, false, false);
        m->click(2, false, true);
        QCOMPARE(m->selectedCount(), 3);
        m->click(1, true, false);
        QCOMPARE(m->selectedLines(), QList<int>({0, 2}));
        m->invertSelection();
        QCOMPARE(m->selectedLines(), QList<int>({1, 3}));
    }

    void batchThereAndBack()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkdir("in");
        const QByteArray big = QByteArray(300000, '\7') + "end";
        write(dir.filePath("in/photo.bin"), big);
        write(dir.filePath("in/empty.txt"), "");
        write(dir.filePath("in/note.txt"), "hello");
        Batch b;
        b.addPaths({dir.path()});
        b.addPaths({dir.filePath("in/note.txt")}); // already there
        QCOMPARE(b.count(), 3);
        QSignalSpy finished(&b, &Batch::finished);
        b.encrypt("p", {}, 0, true);
        QVERIFY(finished.wait(20000));
        QCOMPARE(finished.last(), QVariantList({3, 0}));
        QCOMPARE(QDir(dir.filePath("in")).entryList(QDir::Files | QDir::Hidden), QStringList({"empty.txt.csort", "note.txt.csort", "photo.bin.csort"}));

        write(dir.filePath("in/note.txt"), "a new note"); // must survive
        b.clear();
        b.addPaths({dir.path()});
        QCOMPARE(b.decryptable(), 3);
        b.decrypt("p", {}, false);
        QVERIFY(finished.wait(20000));
        QCOMPARE(b.failures(), 0);
        QCOMPARE(read(dir.filePath("in/photo.bin")), big);
        QCOMPARE(read(dir.filePath("in/empty.txt")), QByteArray());
        QCOMPARE(read(dir.filePath("in/note.txt")), QByteArray("a new note"));
        QCOMPARE(read(dir.filePath("in/note (2).txt")), QByteArray("hello"));

        b.clear();
        b.addPaths({dir.filePath("in/note.txt.csort")});
        b.decrypt("wrong", {}, false);
        QVERIFY(finished.wait(20000));
        QCOMPARE(b.failures(), 1);
        QVERIFY(QDir(dir.filePath("in")).entryList({".*part*"}, QDir::Files | QDir::Hidden).isEmpty());
    }

    void namesInsideFilesCannotEscape()
    {
        QCOMPARE(cs::safeFileName("../../etc/passwd"), QString("passwd"));
        QCOMPARE(cs::safeFileName("C:\\Windows\\x.txt"), QString("x.txt"));
        QCOMPARE(cs::safeFileName(".."), QString());
        QCOMPARE(cs::safeFileName(".bashrc"), QString("bashrc"));
        QCOMPARE(cs::safeFileName(QString::fromUtf8("список.txt")), QString::fromUtf8("список.txt"));
    }

    void onlyWebLinksReachTheBrowser()
    {
        QVERIFY(isSafeLink(QUrl("https://example.com/x")));
        QVERIFY(!isSafeLink(QUrl("file:///etc/passwd")));
        QVERIFY(!isSafeLink(QUrl("javascript:alert(1)")));
        QVERIFY(!isSafeLink(QUrl("--headless")));
        QVERIFY(!isSafeLink(QUrl("http://")));
    }

    void translations()
    {
        const QString folder = QFINDTESTDATA("../src/app/i18n");
        QMap<QString, QJsonObject> all;
        for (const QString &code : Translator::codes()) {
            QJsonParseError e;
            all[code] = QJsonDocument::fromJson(read(folder + '/' + code + ".json"), &e).object();
            QVERIFY2(e.error == QJsonParseError::NoError, qPrintable(code + ": " + e.errorString()));
        }
        static const QRegularExpression slot("\\{\\d\\}");
        for (const QString &key : all["ru"].keys()) {
            const auto slots_ = [&](const QString &code) {
                QStringList s;
                auto it = slot.globalMatch(all[code][key].toString().section('|', 0, 0));
                while (it.hasNext())
                    s << it.next().captured();
                s.sort();
                s.removeDuplicates();
                return s;
            };
            for (const QString &code : Translator::codes()) {
                QVERIFY2(!all[code][key].toString().isEmpty(), qPrintable(code + " has no " + key));
                QVERIFY2(slots_(code) == slots_("ru"), qPrintable(code + ": other slots in " + key));
                const auto forms = all[code][key].toString().count('|');
                if (all["ru"][key].toString().contains('|'))
                    QVERIFY2(forms == (code == "ru" || code == "uk" ? 2 : 1), qPrintable(code + ": plural forms of " + key));
            }
        }
        for (const QString &code : Translator::codes())
            QCOMPARE(all[code].size(), all["ru"].size());

        // every text the interface asks for exists
        QDirIterator it(QFINDTESTDATA("../src/app"), {"*.qml", "*.cpp"}, QDir::Files, QDirIterator::Subdirectories);
        static const QRegularExpression use("(?:Tr\\.t\\(|say\\(\"\\w+\", |m_t->t\\()\"(\\w+)\"\\s*[,)]");
        int uses = 0;
        while (it.hasNext()) {
            const QString file = it.next();
            auto m = use.globalMatch(QString::fromUtf8(read(file)));
            while (m.hasNext()) {
                const QString key = m.next().captured(1);
                ++uses;
                QVERIFY2(all["ru"].contains(key), qPrintable(file + " asks for " + key));
            }
        }
        QVERIFY(uses > 100);
        for (int p = 1; p <= int(Document::WouldExpose); ++p)
            QVERIFY2(all["ru"].contains("problem" + QString::number(p)), qPrintable(QString::number(p)));
    }

    void plurals()
    {
        QCOMPARE(Translator::pluralForm("ru", 1), 0);
        QCOMPARE(Translator::pluralForm("ru", 22), 1);
        QCOMPARE(Translator::pluralForm("ru", 12), 2);
        QCOMPARE(Translator::pluralForm("ru", 111), 2);
        QCOMPARE(Translator::pluralForm("en", 1), 0);
        QCOMPARE(Translator::pluralForm("en", 0), 1);
        QCOMPARE(Translator::pluralForm("el", 5), 1);
    }
};

QTEST_GUILESS_MAIN(TestDocument)
#include "tst_document.moc"
