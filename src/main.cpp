#include "preview_controller.h"
#include "preview_image_provider.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QStandardPaths>
#include <QTranslator>

#include <freesbee/application.h>

namespace {

void installTranslations(QCoreApplication &app)
{
    auto *translator = new QTranslator(&app);
    const QLocale locale = QLocale::system();

    QStringList dirs;
#ifdef PREVIEW_BUILD_TRANSLATIONS
    dirs.append(QStringLiteral(PREVIEW_BUILD_TRANSLATIONS));
#endif
#ifdef PREVIEW_INSTALL_TRANSLATIONS
    dirs.append(QStringLiteral(PREVIEW_INSTALL_TRANSLATIONS));
#endif
    dirs.append(QStandardPaths::locateAll(
        QStandardPaths::GenericDataLocation,
        QStringLiteral("freesbee-preview/translations"),
        QStandardPaths::LocateDirectory));

    for (const QString &dir : dirs) {
        if (translator->load(locale, QStringLiteral("freesbee-preview"), QStringLiteral("_"), dir)) {
            app.installTranslator(translator);
            return;
        }
    }
    delete translator;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-preview"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Preview"));
    app.setApplicationVersion(QStringLiteral(PREVIEW_VERSION));
    app.setOrganizationName(QStringLiteral("Freesbee"));
    app.setOrganizationDomain(QStringLiteral("freesbee.dev"));
    app.setDesktopFileName(QStringLiteral("freesbee-preview"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Freesbee/Preview/assets/icons/freesbee-preview.svg")));

    installTranslations(app);

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate(
        "main", "Image and PDF viewer for the Freesbee desktop."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption demoOpt(
        QStringLiteral("demo"),
        QCoreApplication::translate("main", "Open sample gallery images offline."));
    const QCommandLineOption demoPdfOpt(
        QStringLiteral("demo-pdf"),
        QCoreApplication::translate("main", "Open a sample PDF document offline."));
    const QCommandLineOption darkOpt(
        QStringLiteral("dark"),
        QCoreApplication::translate("main", "Start in dark mode."));

    parser.addOption(demoOpt);
    parser.addOption(demoPdfOpt);
    parser.addOption(darkOpt);
    parser.addPositionalArgument(
        QStringLiteral("file"),
        QCoreApplication::translate("main", "Image or PDF file to open."));
    parser.process(app);

    const bool startDark = parser.isSet(darkOpt);
    PreviewController controller(startDark);

    if (parser.isSet(demoPdfOpt)) {
        controller.loadDemoPdf(true);
    } else if (parser.isSet(demoOpt)) {
        controller.loadDemoImage();
    } else if (!parser.positionalArguments().isEmpty()) {
        controller.openFile(parser.positionalArguments().first());
    }

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    engine.addImageProvider(QStringLiteral("preview"), new PreviewImageProvider(&controller));
    engine.setInitialProperties({{QStringLiteral("controller"), QVariant::fromValue(&controller)}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("Freesbee.Preview"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
