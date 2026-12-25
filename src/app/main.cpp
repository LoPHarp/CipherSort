// LoPHarp · CipherSort
#include "appcontroller.h"
#include "crypto/secret.h"
#include "translator.h"

#include <QCommandLineParser>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSettings>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("LoPHarp");
    QCoreApplication::setApplicationName("CipherSort");
    QCoreApplication::setApplicationVersion(CIPHERSORT_VERSION);
    QGuiApplication::setDesktopFileName("ciphersort");
    QGuiApplication::setWindowIcon(QIcon(":/icons/ciphersort-128.png"));
    QQuickStyle::setStyle("Basic");

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("files", "Files to open", "[files...]");
    parser.process(app);

    if (!cs::initCrypto())
        qFatal("libsodium did not start");
    for (const char *name : {"Tektur-400", "Tektur-500", "Tektur-600", "Tektur-700", "JetBrainsMono-Regular", "JetBrainsMono-Bold", "codicon"})
        QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/%1.ttf").arg(QLatin1String(name)));

    Translator translator;
    translator.setLanguage(QSettings().value("language", Translator::systemLanguage()).toString());
    QObject::connect(&translator, &Translator::languageChanged, [&] { QSettings().setValue("language", translator.language()); });

    AppController controller(&translator);
    controller.restoreSession();
    for (const QString &file : parser.positionalArguments())
        controller.open(file);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &controller);
    engine.rootContext()->setContextProperty("i18n", &translator);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("CipherSort", "Main");
    return app.exec();
}
