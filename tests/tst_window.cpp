// LoPHarp · CipherSort
// The real window, driven with a mouse and a keyboard
#include "../tools/screenshots/stage.h"
#include "appcontroller.h"
#include "crypto/secret.h"

#include <QClipboard>
#include <QFontDatabase>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

static QStringList s_warnings;
static void collect(QtMsgType type, const QMessageLogContext &, const QString &text)
{
    if (type >= QtWarningMsg && (text.contains(".qml") || text.contains("QML")))
        s_warnings << text;
    fprintf(stderr, "%s\n", qPrintable(text));
}

class TestWindow : public QObject
{
    Q_OBJECT
    QTemporaryDir m_home;
    std::unique_ptr<Translator> m_t;
    std::unique_ptr<AppController> m_app;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    std::unique_ptr<Stage> m_stage;

    QString file(const QString &name, const QByteArray &bytes)
    {
        const QString path = m_home.filePath(name);
        QFile f(path);
        if (f.open(QIODevice::WriteOnly))
            f.write(bytes);
        return path;
    }
    static QByteArray read(const QString &path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    Document *doc() const { return m_app->current(); }
    QString says(const char *key) const { return m_t->t(key); }
    QQuickItem *list() const { return m_stage->kind("LineView"); }
    QPointF row(int r, double x = 200) const
    {
        const double h = list()->property("rowHeight").toDouble();
        return list()->mapToScene({x, r * h + h / 2 - list()->property("contentY").toDouble()});
    }
    void doubleClick(const QPointF &at)
    {
        QTest::mouseMove(m_stage->w, at.toPoint());
        QTest::mouseDClick(m_stage->w, Qt::LeftButton, {}, at.toPoint());
        m_stage->frame();
    }
    void ready() { m_stage->until([&] { return !doc() || !doc()->isBusy(); }); }

private slots:
    void initTestCase()
    {
        qInstallMessageHandler(collect);
        qputenv("XDG_CONFIG_HOME", m_home.path().toUtf8());
        QCoreApplication::setOrganizationName("LoPHarp");
        QCoreApplication::setApplicationName("CipherSortTest");
        QCoreApplication::setApplicationVersion("test");
        QSettings().clear();
        QQuickStyle::setStyle("Basic");
        QVERIFY(cs::initCrypto());
        for (const QString &font : QDir(":/fonts").entryList({"*.ttf"}))
            QFontDatabase::addApplicationFont(":/fonts/" + font);
    }
    void init()
    {
        QSettings().clear();
        QSettings().setValue("level", 0); // the fast one, the test is not about waiting
        m_t = std::make_unique<Translator>();
        m_t->setLanguage("en");
        m_app = std::make_unique<AppController>(m_t.get());
        m_engine = std::make_unique<QQmlApplicationEngine>();
        m_engine->rootContext()->setContextProperty("app", m_app.get());
        m_engine->rootContext()->setContextProperty("i18n", m_t.get());
        m_engine->loadFromModule("CipherSort", "Main");
        QVERIFY(!m_engine->rootObjects().isEmpty());
        auto *w = qobject_cast<QQuickWindow *>(m_engine->rootObjects().first());
        w->showNormal();
        w->resize(1440, 880);
        QVERIFY(QTest::qWaitForWindowExposed(w));
        w->requestActivate();
        m_stage = std::make_unique<Stage>(w, m_home.path());
        m_stage->clock.install();
        m_stage->wait(200);
    }
    void cleanup()
    {
        m_stage->clock.uninstall();
        m_stage.reset();
        m_engine.reset();
        m_app.reset();
        const QStringList warnings = std::exchange(s_warnings, {});
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
    }

    void tabsStayInSight()
    {
        Stage &s = *m_stage;
        s.w->resize(980, 620);
        for (int i = 1; i <= 7; ++i)
            m_app->open(file(QString("a list with a long name %1.txt").arg(i), "x\n"));
        s.wait(200);
        const auto inSight = [&](const QString &name) {
            QQuickItem *tab = s.words(name);
            const double x = tab ? tab->mapToScene({0, 0}).x() : -1;
            return x > 0 && x + tab->width() < s.w->width() - 144; // the window buttons
        };
        QVERIFY(inSight("a list with a long name 7.txt"));
        m_app->setCurrentIndex(0);
        s.wait(200);
        QVERIFY(inSight("a list with a long name 1.txt"));
        s.key(Qt::Key_N, Qt::ControlModifier);
        s.wait(200);
        QVERIFY(inSight(says("newList")));
    }
    void editInPlace()
    {
        Stage &s = *m_stage;
        const QString path = file("a.txt", "one\ntwo\nthree\n");
        m_app->open(path);
        s.wait(200);
        doubleClick(row(1));
        QCOMPARE(list()->property("editing").toInt(), 1);
        s.type("!");
        QCOMPARE(doc()->lines()[1], QString("two!"));
        s.key(Qt::Key_Left);
        s.key(Qt::Key_Return); // splits before "!"
        QCOMPARE(doc()->lines().mid(0, 4), QStringList({"one", "two", "!", "three"}));
        QCOMPARE(list()->property("editing").toInt(), 2);
        s.key(Qt::Key_Backspace); // and joins again
        QCOMPARE(doc()->lines().mid(0, 3), QStringList({"one", "two!", "three"}));
        s.key(Qt::Key_Down);
        QCOMPARE(list()->property("editing").toInt(), 2);
        s.key(Qt::Key_End);
        s.type(" more");
        QCOMPARE(doc()->lines()[2], QString("three more"));
        s.key(Qt::Key_Escape);
        QCOMPARE(list()->property("editing").toInt(), -1);
        QVERIFY(doc()->isModified());
        s.key(Qt::Key_S, Qt::ControlModifier);
        QCOMPARE(read(path), QByteArray("one\ntwo!\nthree more\n"));
        QVERIFY(!doc()->isModified());
        for (int i = 0; i < 20 && doc()->canUndo(); ++i)
            s.key(Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(doc()->lines().mid(0, 3), QStringList({"one", "two", "three"}));
    }

    void pasteManyLinesWhileEditing()
    {
        Stage &s = *m_stage;
        m_app->open(file("p.txt", "a\nz\n"));
        s.wait(200);
        doubleClick(row(0));
        QGuiApplication::clipboard()->setText("1\n2\n3");
        s.key(Qt::Key_V, Qt::ControlModifier);
        QCOMPARE(doc()->lines().mid(0, 4), QStringList({"a1", "2", "3", "z"}));
        s.type("!");
        QCOMPARE(doc()->lines()[2], QString("3!"));
    }

    void keyboardAndSelection()
    {
        Stage &s = *m_stage;
        m_app->open(file("k.txt", "1\n2\n3\n4\n5\n"));
        s.wait(200);
        LineModel *lines = doc()->model();
        s.click(row(1));
        QCOMPARE(lines->selectedLines(), QList<int>({1}));
        s.key(Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(lines->selectedLines(), QList<int>({1, 2}));
        s.key(Qt::Key_Down, Qt::AltModifier); // moves both down
        QCOMPARE(doc()->lines().mid(0, 5), QStringList({"1", "4", "2", "3", "5"}));
        s.click(row(0));
        s.click(row(4), Qt::ControlModifier);
        QCOMPARE(lines->selectedLines(), QList<int>({0, 4}));
        s.key(Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), QString("1\n5"));
        s.key(Qt::Key_Delete);
        QCOMPARE(doc()->lines().mid(0, 3), QStringList({"4", "2", "3"}));
        // drag over the lines
        QTest::mousePress(s.w, Qt::LeftButton, {}, row(0).toPoint());
        QTest::mouseMove(s.w, row(1).toPoint());
        QTest::mouseMove(s.w, row(2).toPoint());
        QTest::mouseRelease(s.w, Qt::LeftButton, {}, row(2).toPoint());
        QCOMPARE(lines->selectedLines(), QList<int>({0, 1, 2}));
        s.key(Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(lines->selectedCount(), lines->count());
        s.key(Qt::Key_Escape);
        QCOMPARE(lines->selectedCount(), 0);
        // the menu under the right button
        s.click(row(1), {}, Qt::RightButton);
        s.wait(300);
        s.click(says("remove"));
        s.wait(300);
        QCOMPARE(doc()->lines().mid(0, 2), QStringList({"4", "3"}));
    }

    void sortByRecipe()
    {
        Stage &s = *m_stage;
        m_app->open(file("s.txt", "pear\napple\nPear\nfig\n"));
        s.settle();
        s.click(says("presetClean"));
        s.settle();
        s.click(says("sortApply"));
        s.wait(1500);
        QCOMPARE(doc()->lines(), QStringList({"pear", "apple", "fig"}));
        s.settle();
        s.click(says("presetAz"));
        s.settle();
        s.click(says("sortApply"));
        s.wait(1500);
        QCOMPARE(doc()->lines(), QStringList({"apple", "fig", "pear"}));
        s.settle();
        QVERIFY(s.words(says("alreadySorted")));
        QCOMPARE(s.w->activeFocusItem(), list()); // the keyboard is back in the list
        s.key(Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(doc()->lines(), QStringList({"pear", "apple", "fig"}));
    }

    void lockAndOpen()
    {
        Stage &s = *m_stage;
        const QString path = file("secret.txt", "first secret\nsecond secret\n");
        m_app->open(path);
        s.wait(200);
        s.key(Qt::Key_L, Qt::ControlModifier); // shows the protection panel
        s.wait(200);
        QVERIFY(s.words(says("encrypt")));
        s.click(s.kind("SecretField"));
        s.type("orbit-velvet-canyon");
        s.key(Qt::Key_Return);
        s.type("orbit-velvet-canyon");
        s.click(says("encrypt"));
        ready();
        QCOMPARE(doc()->state(), Document::Locked);
        QCOMPARE(doc()->path(), path + ".csort");
        QVERIFY(!read(path + ".csort").contains("secret"));
        QVERIFY(!QFile::exists(path)); // the file itself was encrypted
        s.wait(2500);

        s.type("wrong"); // the field is ready for typing
        s.key(Qt::Key_Return);
        ready();
        s.wait(300);
        QCOMPARE(doc()->state(), Document::Locked);
        QVERIFY(s.words(says("problem4")));
        s.type("orbit-velvet-canyon"); // replaces the wrong one
        s.key(Qt::Key_Return);
        ready();
        s.wait(2500);
        QCOMPARE(doc()->state(), Document::Unlocked);
        QCOMPARE(doc()->lines().first(), QString("first secret"));

        doubleClick(row(0));
        s.type(" changed");
        s.key(Qt::Key_Escape);
        s.key(Qt::Key_L, Qt::ControlModifier); // saves and locks
        s.until([&] { return doc()->state() == Document::Locked; });
        QCOMPARE(doc()->state(), Document::Locked);
        QVERIFY(!read(path + ".csort").contains("changed"));
        s.wait(2500);
        s.type("orbit-velvet-canyon");
        s.key(Qt::Key_Return);
        ready();
        QCOMPARE(doc()->lines().first(), QString("first secret changed"));

        // and back: the file itself is open text again
        s.wait(2500);
        s.click(says("decrypt"));
        s.wait(300);
        QVERIFY(s.words(says("decryptTitle")));
        s.click(s.find([&](QQuickItem *i) { return i->property("text").toString() == says("decrypt") && i->property("glyph").toString().isEmpty() && i->property("filled").isValid(); }));
        s.wait(300);
        QCOMPARE(doc()->state(), Document::Plain);
        QCOMPARE(doc()->path(), path);
        QVERIFY(!QFile::exists(path + ".csort"));
        QVERIFY(read(path).startsWith("first secret changed"));
    }

    // Ctrl with plus and minus, never beyond what the window holds
    void zoom()
    {
        Stage &s = *m_stage;
        m_app->setZoom(1.2);
        s.key(Qt::Key_Plus, Qt::ControlModifier);
        QCOMPARE(m_app->zoom(), 1.3);
        s.key(Qt::Key_Minus, Qt::ControlModifier);
        QCOMPARE(m_app->zoom(), 1.2);
        m_app->setZoom(5);
        QCOMPARE(m_app->zoom(), 2.0);
        s.key(Qt::Key_0, Qt::ControlModifier);
        QCOMPARE(m_app->zoom(), 1.2);
    }

    // a picture is not an old encrypted file: it is offered for encryption
    void openPicture()
    {
        Stage &s = *m_stage;
        const QString path = file("photo.jpg", QByteArray::fromHex("ffd8ffe000104a46494600010100000100010000") + QByteArray(200, '\x01'));
        const auto tabs = m_app->documentObjects().size();
        m_app->open(path);
        s.wait(400);
        QCOMPARE(m_app->documentObjects().size(), tabs);
        QCOMPARE(m_app->batch()->rowCount(), 1);
        QCOMPARE(s.w->property("tool").toString(), QString("batch"));
    }

    void findAndReplace()
    {
        Stage &s = *m_stage;
        m_app->open(file("f.txt", "red cat\nblue dog\nred bird\n"));
        s.wait(200);
        s.key(Qt::Key_H, Qt::ControlModifier);
        s.type("red");
        s.settle();
        QCOMPARE(m_app->search()->count(), 2);
        QVERIFY(s.words(m_t->t("findCount", 1, 2)));
        s.key(Qt::Key_Return);
        QCOMPARE(m_app->search()->current(), 1);
        s.click(s.words(says("replaceAll")));
        s.settle();
        QCOMPARE(doc()->lines().first(), QString(" cat"));
        s.key(Qt::Key_Escape);
        s.wait(100);
        QVERIFY(!s.words(says("replaceAll")));
    }

    void askBeforeLosing()
    {
        Stage &s = *m_stage;
        const QString path = file("u.txt", "line\n");
        m_app->open(path);
        s.wait(200);
        doubleClick(row(0));
        s.type("!");
        s.key(Qt::Key_Escape);
        s.key(Qt::Key_W, Qt::ControlModifier);
        s.wait(300);
        QVERIFY(s.words(says("unsavedTitle")));
        s.click(says("cancel"));
        s.wait(300);
        QVERIFY(doc());
        s.key(Qt::Key_W, Qt::ControlModifier);
        s.wait(300);
        s.click(says("dontSave"));
        s.wait(300);
        QVERIFY(!doc());
        QCOMPARE(read(path), QByteArray("line\n"));

        // somebody else wrote the file meanwhile
        m_app->open(path);
        s.wait(200);
        doubleClick(row(0));
        s.type("!");
        s.key(Qt::Key_Escape);
        QTest::qWait(20);
        file("u.txt", "other program\n");
        s.key(Qt::Key_S, Qt::ControlModifier);
        s.wait(300);
        QVERIFY(s.words(says("changedTitle")));
        s.click(says("overwrite"));
        s.wait(300);
        QCOMPARE(read(path), QByteArray("line!\n"));
    }

    void everyPanelInEveryLanguage()
    {
        Stage &s = *m_stage;
        m_app->open(file("l.txt", "https://example.com/a\nhttps://example.org/b\n"));
        for (const QString &code : Translator::codes()) {
            m_t->setLanguage(code);
            for (const char *tool : {"toolProtect", "toolLinks", "toolEdit", "toolBatch", "toolHistory", "toolSettings", "toolSort"}) {
                s.click(says(tool));
                s.wait(100);
            }
        }
        for (const QSize size : {QSize(980, 620), QSize(1920, 1080)}) {
            s.w->resize(size);
            s.wait(200);
        }
        QCOMPARE(m_app->links()->total(), 2);
    }
};

int main(int argc, char *argv[])
{
    qputenv("QSG_RENDER_LOOP", "basic");
    QGuiApplication app(argc, argv);
    TestWindow test;
    return QTest::qExec(&test, argc, argv);
}
#include "tst_window.moc"
