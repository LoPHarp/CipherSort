#include "appcontroller.h"
#include "crypto/secret.h"
#include "stage.h"

#include <QFontDatabase>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSettings>
#include <QTemporaryDir>

namespace {
void write(const QString &path, const QString &text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly))
        f.write(text.toUtf8());
}

// Nothing here is real
void makeFolder(const QString &root)
{
    const QStringList links = {
        "https://github.com/qt/qtbase", "https://www.youtube.com/watch?v=dQw4w9WgXcQ", "https://habr.com/ru/articles/780000/",
        "https://en.wikipedia.org/wiki/Argon2", "https://store.steampowered.com/app/620/Portal_2/", "https://github.com/jedisct1/libsodium",
        "https://doc.qt.io/qt-6/qtquick-index.html", "https://github.com/qt/qtbase?utm_source=chat", "https://stackoverflow.com/questions/11227809",
        "https://www.youtube.com/watch?v=9bZkp7q19f0", "https://habr.com/ru/articles/790000/", "https://en.wikipedia.org/wiki/ChaCha20-Poly1305",
        "https://store.steampowered.com/app/570/Dota_2/", "https://www.youtube.com/watch?v=dQw4w9WgXcQ", "https://doc.qt.io/qt-6/qabstractlistmodel.html",
        "https://github.com/ninja-build/ninja", "https://habr.com/ru/articles/780000/#comments", "https://stackoverflow.com/questions/231767",
        "https://en.wikipedia.org/wiki/Entropy_(information_theory)", "https://github.com/JetBrains/JetBrainsMono", "https://store.steampowered.com/app/620/Portal_2/",
        "https://doc.qt.io/qt-6/qtqml-index.html", "https://github.com/jedisct1/libsodium/", "https://www.youtube.com/watch?v=kJQP7kiw5Fk",
        "https://cmake.org/cmake/help/latest/", "https://habr.com/ru/articles/800000/", "https://stackoverflow.com/questions/11227809",
        "https://en.wikipedia.org/wiki/Argon2", "https://github.com/microsoft/vscode-codicons", "https://cmake.org/cmake/help/latest/manual/cmake-qt.7.html",
        "https://store.steampowered.com/app/400/Portal/", "https://github.com/KDE/kwin", "https://doc.qt.io/qt-6/qtquick-index.html",
        "https://habr.com/ru/articles/790000/", "https://www.youtube.com/watch?v=9bZkp7q19f0&feature=share", "https://github.com/qt/qtdeclarative",
        "https://en.wikipedia.org/wiki/Merge_sort", "https://stackoverflow.com/questions/3437059", "https://github.com/KDE/plasma-desktop"};
    write(root + "/Закладки.txt", links.join('\n') + '\n');
    write(root + "/План на неделю.txt",
          "Понедельник: собрать стенд, проверить датчики\nВторник: созвон с Мариной в 11:30\nСреда: сдать макет сайта\nЧетверг: купить блок питания 12 В\n"
          "Пятница: резервная копия\nСуббота: велосипед, если без дождя\nВоскресенье: ничего не планировать\n");
    write(root + "/Расходы.csv", "2026-12-03;продукты;1 240,50\n2026-12-01;связь;300\n2026-12-14;железо;4 890\n2026-12-09;продукты;980,20\n2026-12-20;подарки;2 500\n"
                                 "2026-12-11;транспорт;410\n2026-12-17;продукты;1 105,70\n2026-12-05;железо;760\n");
    write(root + "/Коды/Запасные коды.txt", "Почта  8391-2210\nПочта  1120-7754\nФорум  6605-9918\nИгры   4417-3302\nИгры   9086-5521\nОблако  7743-1096\n");
    write(root + "/Коды/Wi-Fi гостевой.txt", "Сеть: Гостевая\nПароль: made-up-example\n");
    write(root + "/Игры.txt", "Portal 2\nHades\nStardew Valley\nCeleste\nHollow Knight\nportal 2\nFactorio\nOuter Wilds\nHades\nDisco Elysium\n");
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
    const QString folder = home.path() + "/Списки";
    makeFolder(folder);

    Translator t;
    t.setLanguage(argc > 2 ? argv[2] : "en");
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

    s.wait(2500);
    s.shot("0-start");
    controller.files()->setRoot(folder);
    controller.open(folder + "/Закладки.txt");
    s.wait(900);
    s.shot("1-list");
    s.click(tr("presetSites"));
    s.wait(1200);
    s.shot("2-preview");
    s.click(tr("sortApply"));
    s.wait(420);
    s.shot("3-flight");
    s.wait(1500);
    s.shot("4-sorted");
    s.click(tr("toolProtect"));
    s.wait(700);
    s.click(s.words(tr("password")) ? s.kind("SecretField") : nullptr);
    s.type("orbit-velvet-canyon-88");
    s.key(Qt::Key_Return);
    s.type("orbit-velvet-canyon-88");
    s.wait(400);
    s.shot("5-protect");
    s.click(tr("encrypt"));
    s.until(idle);
    s.wait(520);
    s.shot("6-wave");
    s.wait(2500);
    s.shot("7-locked");
    s.type("orbit-velvet-canyon-88");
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
    controller.batch()->addUrls({QUrl::fromLocalFile(folder + "/Расходы.csv"), QUrl::fromLocalFile(folder + "/Игры.txt"), QUrl::fromLocalFile(folder + "/Коды/Запасные коды.txt")});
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
