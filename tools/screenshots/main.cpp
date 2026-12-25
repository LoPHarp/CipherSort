// LoPHarp · CipherSort
#include "appcontroller.h"
#include "crypto/secret.h"
#include "film.h"
#include "samples.h"
#include "stage.h"

#include <QFontDatabase>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSettings>
#include <QTemporaryDir>

// Rare states, to look at while working on the interface
static void corners(Stage &s, AppController &app, Translator &t, const QString &folder, const Samples &names)
{
    const auto idle = [&] { return !app.current() || !app.current()->isBusy(); };
    const auto line = [&](int row) {
        QQuickItem *list = s.kind("LineView");
        const double h = list->property("rowHeight").toDouble();
        return list->mapToScene({260, row * h + h / 2});
    };
    app.setLevel(0);
    app.files()->setRoot(folder);
    app.files()->toggle(0);
    app.open(folder + '/' + names.codes + '/' + names.backup);
    app.open(folder + '/' + names.week);
    s.wait(300);
    s.click(line(1));
    s.click(line(3), Qt::ShiftModifier);
    s.click(line(2), {}, Qt::RightButton);
    s.wait(300);
    s.shot("c1-menu");
    s.key(Qt::Key_Escape);
    s.wait(200);
    s.click(t.t("toolProtect"));
    s.wait(300);
    app.current()->hideSelected("made-up");
    s.until(idle);
    s.wait(300);
    s.settle();
    s.shot("c2-hidden");
    app.currentIndex();
    s.click(s.find([](QQuickItem *i) { return i->property("glyph").toString() == "wand" && i->property("accent").isValid(); }));
    s.wait(300);
    s.shot("c3-generator");
    s.key(Qt::Key_W, Qt::ControlModifier);
    s.wait(400);
    s.shot("c4-unsaved");
    s.key(Qt::Key_Escape);
    s.wait(300);
    app.batch()->addUrls({QUrl::fromLocalFile(folder + '/' + names.spending), QUrl::fromLocalFile(folder + '/' + names.games), QUrl::fromLocalFile(folder + '/' + names.bookmarks)});
    app.batch()->encrypt("made-up", {}, 0, false);
    s.click(t.t("toolBatch"));
    s.until([&] { return !app.batch()->isRunning(); });
    s.wait(400);
    s.shot("c5-batch");
    app.newDocument();
    s.wait(300);
    s.shot("c6-empty");
    app.open(folder + '/' + names.spending);
    s.click(t.t("toolSort"));
    app.sorting()->setGroupBy(4);
    app.sorting()->setColumn(2);
    app.sorting()->setHeaders(true);
    s.settle();
    s.wait(1000);
    s.w->resize(980, 620);
    s.wait(300);
    s.shot("c7-small");
    s.w->resize(1920, 1080);
    s.wait(300);
    s.shot("c8-large");
    s.w->resize(1440, 880);
    QFile old(folder + "/v2.bin");
    if (old.open(QIODevice::WriteOnly)) {
        QFile sample(QStringLiteral(SAMPLES "/v2-rc4.bin"));
        if (sample.open(QIODevice::ReadOnly))
            old.write(sample.readAll());
        old.close();
        app.open(old.fileName());
        s.wait(400);
        s.shot("c9-old");
    }
    for (const char *code : {"en", "uk", "el"}) {
        t.setLanguage(code);
        s.click(t.t("toolProtect"));
        app.setCurrentIndex(1);
        s.wait(500);
        s.shot(QString("d-%1-protect").arg(code));
        s.click(t.t("toolSort"));
        s.wait(300);
        s.shot(QString("d-%1-sort").arg(code));
    }
}

int main(int argc, char *argv[])
{
    QTemporaryDir home;
    qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
    qputenv("XDG_DATA_HOME", home.path().toUtf8());
    qputenv("QSG_RENDER_LOOP", "basic");
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("LoPHarp");
    QCoreApplication::setApplicationName("CipherSort");
    QCoreApplication::setApplicationVersion(CIPHERSORT_VERSION);
    QQuickStyle::setStyle("Basic");
    cs::initCrypto();
    for (const QString &font : QDir(":/fonts").entryList({"*.ttf"}))
        QFontDatabase::addApplicationFont(":/fonts/" + font);

    const QString out = argc > 1 ? argv[1] : ".";
    QDir().mkpath(out);
    qputenv("HOME", home.path().toUtf8()); // so that the pictures say ~
    const QString language = argc > 2 ? argv[2] : "en";
    const Samples names(language);
    const QString folder = home.path() + '/' + names.folder;
    names.write(folder);

    Translator t;
    t.setLanguage(language);
    AppController controller(&t);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &controller);
    engine.rootContext()->setContextProperty("i18n", &t);
    engine.loadFromModule("CipherSort", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    window->showNormal();
    window->resize(1440, 880);
    Stage s(window, out);
    s.clock.install();
    window->requestActivate();
    s.wait(400);
    const auto tr = [&](const char *key) { return t.t(key); };
    const auto idle = [&] { return !controller.current() || !controller.current()->isBusy(); };

    const QString scene = argc > 3 ? argv[3] : "readme";
    if (scene == "corners") {
        corners(s, controller, t, folder, names);
        return 0;
    }
    if (scene == "film") {
        window->resize(1440, 756); // with the words under it 1920x1080 at a scale of 4/3
        if (argc > 4)
            s.fps = QByteArray(argv[4]).toInt();
        return film(s, controller, t, language, folder, names);
    }

    s.wait(2500);
    s.shot("0-start");
    controller.files()->setRoot(folder);
    controller.open(folder + '/' + names.bookmarks);
    s.wait(900);
    s.shot("1-list");
    s.click(tr("presetSites"));
    s.wait(1200);
    s.shot("2-preview");
    s.click(s.button(tr("sortApply")));
    s.wait(420);
    s.shot("3-flight");
    s.wait(1500);
    s.shot("4-sorted");
    s.click(tr("toolProtect"));
    s.wait(700);
    s.click(s.words(tr("password")) ? s.kind("SecretField") : nullptr);
    s.type("orbit-velvet-canyon-mango-88");
    s.key(Qt::Key_Return);
    s.type("orbit-velvet-canyon-mango-88");
    s.wait(400);
    s.shot("5-protect");
    s.click(tr("encrypt"));
    s.until(idle);
    s.wait(520);
    s.shot("6-wave");
    s.wait(2500);
    s.shot("7-locked");
    s.type("orbit-velvet-canyon-mango-88");
    s.key(Qt::Key_Return);
    s.until(idle);
    s.wait(400);
    s.shot("8-unlock-wave");
    s.wait(2500);
    s.shot("9-unlocked");
    s.click(tr("toolLinks"));
    s.wait(500);
    s.shot("10-links");
    s.click(tr("toolEdit"));
    s.wait(400);
    s.shot("11-edit");
    s.click(tr("toolHistory"));
    s.wait(400);
    s.shot("12-history");
    s.click(tr("toolBatch"));
    controller.batch()->addUrls({QUrl::fromLocalFile(folder + '/' + names.spending), QUrl::fromLocalFile(folder + '/' + names.games), QUrl::fromLocalFile(folder + '/' + names.codes + '/' + names.backup)});
    s.wait(500);
    s.shot("13-batch");
    s.click(tr("toolSettings"));
    s.wait(400);
    s.shot("14-settings");
    s.key(Qt::Key_F, Qt::ControlModifier);
    s.type("git");
    s.wait(500);
    s.shot("15-find");
    return 0;
}
