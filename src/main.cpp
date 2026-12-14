#include "catalog.h"
#include "dependencies.h"
#include "iconimage.h"
#include "items.h"
#include "pdfpages.h"
#include "theme.h"
#include "toolcontroller.h"
#include "tools.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QStandardPaths>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>
#include <cstdio>
#include <unistd.h>

namespace {

struct Options {
    bool items = false;
    bool dependencies = false;
    bool version = false;
    bool help = false;
    QString tool;
    QStringList files;
};

void printUsage(FILE *out) {
    std::fprintf(out,
                 "folio-pdf-toolkit — advanced PDF tools for Folio\n"
                 "\n"
                 "Usage: folio-pdf-toolkit [--tool merge|split|compress|extract|images] [files…]\n"
                 "       folio-pdf-toolkit --items     the plugin section's rows, as JSON\n"
                 "       folio-pdf-toolkit --deps      which programs are here, as JSON\n"
                 "       folio-pdf-toolkit --version\n");
}

bool parseOptions(const QStringList &arguments, Options *options) {
    for (qsizetype i = 0; i < arguments.size(); ++i) {
        const QString &argument = arguments.at(i);
        if (argument == QLatin1String("--items")) {
            options->items = true;
        } else if (argument == QLatin1String("--deps")) {
            options->dependencies = true;
        } else if (argument == QLatin1String("--version") || argument == QLatin1String("-v")) {
            options->version = true;
        } else if (argument == QLatin1String("--help") || argument == QLatin1String("-h")) {
            options->help = true;
        } else if (argument == QLatin1String("--tool")) {
            if (i + 1 >= arguments.size())
                return false;
            options->tool = arguments.at(++i);
        } else if (argument.startsWith(QLatin1String("--tool="))) {
            options->tool = argument.section(QLatin1Char('='), 1);
        } else if (argument.startsWith(QLatin1Char('-'))) {
            return false;
        } else {
            options->files << argument;
        }
    }
    return true;
}

// One window per person: a second launch hands its tool and files to the
// window already open, which raises itself. Without this, opening the same
// tool twice leaves two windows, one of them empty.
QString serverName() {
    const QString chosen = QString::fromLocal8Bit(qgetenv("PDF_TOOLKIT_SOCKET"));
    if (!chosen.isEmpty())
        return chosen;
    return QStringLiteral("folio-pdf-toolkit-") + QString::number(::getuid());
}

// One line in the same record launch writes, when a request is handed over.
void recordHandover(const QString &tool, int files) {
    const QString state = QStandardPaths::writableLocation(QStandardPaths::StateLocation)
                          + QStringLiteral("/folio-pdf-toolkit");
    QDir().mkpath(state);
    QFile log(state + QStringLiteral("/launch.log"));
    if (!log.open(QIODevice::Append))
        return;
    log.write(QStringLiteral("%1 window tool=%2 files=%3\n")
                  .arg(QDateTime::currentDateTime().toString(Qt::ISODate), tool)
                  .arg(files)
                  .toUtf8());
}

bool handOverToRunningWindow(const QString &tool, const QStringList &files) {
    QLocalSocket socket;
    socket.connectToServer(serverName());
    if (!socket.waitForConnected(300))
        return false;
    const QJsonObject message{{QStringLiteral("tool"), tool},
                              {QStringLiteral("files"), QJsonArray::fromStringList(files)}};
    socket.write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
    socket.waitForBytesWritten(500);
    socket.disconnectFromServer();
    return true;
}

// The plugin's commands have to answer without a display and without a
// window, so they run before any QGuiApplication exists.
int answerOnStandardOutput(const QJsonObject &answer) {
    const QByteArray json = QJsonDocument(answer).toJson(QJsonDocument::Compact) + '\n';
    std::fwrite(json.constData(), 1, size_t(json.size()), stdout);
    std::fflush(stdout);
    return 0;
}

}  // namespace

int main(int argc, char *argv[]) {
    QStringList arguments;
    for (int i = 1; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);

    Options options;
    if (!parseOptions(arguments, &options)) {
        printUsage(stderr);
        return 2;
    }
    if (options.help) {
        printUsage(stdout);
        return 0;
    }
    if (options.version) {
        std::fprintf(stdout, "folio-pdf-toolkit 0.1.0\n");
        return 0;
    }

    if (options.items || options.dependencies) {
        QCoreApplication app(argc, argv);
        const Catalog catalog;
        const QVector<DependencyInfo> dependencies = probeDependencies();
        if (options.items)
            return answerOnStandardOutput(pluginItems(catalog, dependencies));

        QJsonArray list;
        for (const DependencyInfo &info : dependencies) {
            list.append(QJsonObject{{QStringLiteral("id"), info.id},
                                    {QStringLiteral("name"), info.name},
                                    {QStringLiteral("binary"), info.binary},
                                    {QStringLiteral("available"), info.available},
                                    {QStringLiteral("version"), info.version},
                                    {QStringLiteral("install"), info.install}});
        }
        return answerOnStandardOutput(QJsonObject{{QStringLiteral("language"), catalog.language()},
                                                  {QStringLiteral("dependencies"), list}});
    }

    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("folio-pdf-toolkit"));
    QCoreApplication::setOrganizationName(QStringLiteral("folio-pdf-toolkit"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Folio PDF Toolkit"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QGuiApplication::setDesktopFileName(QStringLiteral("folio-pdf-toolkit"));
    app.setWindowIcon(QIcon(QStringLiteral(":/folio-pdf-toolkit.svg")));

    // A request for a tool goes to the window already open, if there is one.
    if (!options.tool.isEmpty() || !options.files.isEmpty()) {
        if (handOverToRunningWindow(options.tool, options.files))
            return 0;
    }

    bool known = options.tool.isEmpty();
    for (const ToolSpec &spec : toolSpecs())
        known = known || spec.id == options.tool;
    if (!known) {
        std::fprintf(stderr, "folio-pdf-toolkit: no tool called \"%s\"\n", qPrintable(options.tool));
        options.tool.clear();
    }

    Catalog catalog;
    Theme theme;
    Dependencies dependencies;
    dependencies.refresh();
    ToolController controller;

    QVariantList tools;
    for (const ToolSpec &spec : toolSpecs()) {
        tools << QVariantMap{{QStringLiteral("id"), spec.id},
                             {QStringLiteral("icon"), spec.icon},
                             {QStringLiteral("nameKey"), spec.nameKey},
                             {QStringLiteral("shortKey"), spec.shortKey},
                             {QStringLiteral("needs"), spec.needs}};
    }
    QVariantList files;
    for (const QString &file : std::as_const(options.files))
        files << file;

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("toolicon"), new IconImageProvider);
    engine.addImageProvider(QStringLiteral("pdfpage"), new PdfPages);
    QQmlContext *context = engine.rootContext();
    context->setContextProperty(QStringLiteral("i18n"), &catalog);
    context->setContextProperty(QStringLiteral("theme"), &theme);
    context->setContextProperty(QStringLiteral("deps"), &dependencies);
    context->setContextProperty(QStringLiteral("tool"), &controller);
    context->setContextProperty(QStringLiteral("tools"), tools);
    context->setContextProperty(QStringLiteral("initialTool"), options.tool);
    context->setContextProperty(QStringLiteral("initialFiles"), files);

    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;
    QObject *root = engine.rootObjects().constFirst();

    // Listen for the next launch, which will hand its files over.
    auto *server = new QLocalServer(&app);
    QLocalServer::removeServer(serverName());
    if (server->listen(serverName())) {
        QObject::connect(server, &QLocalServer::newConnection, server, [server, root] {
            while (QLocalSocket *socket = server->nextPendingConnection()) {
                QObject::connect(socket, &QLocalSocket::disconnected, socket,
                                 &QLocalSocket::deleteLater);
                socket->waitForReadyRead(500);
                const QJsonObject message = QJsonDocument::fromJson(socket->readAll()).object();
                const QString tool = message.value(QStringLiteral("tool")).toString();
                QStringList files;
                for (const QJsonValue &file : message.value(QStringLiteral("files")).toArray())
                    files << file.toString();

                if (auto *window = qobject_cast<QQuickWindow *>(root)) {
                    window->raise();
                    window->requestActivate();
                }
                recordHandover(tool, int(files.size()));
                if (!tool.isEmpty())
                    QMetaObject::invokeMethod(root, "openTool",
                                              Q_ARG(QVariant, QVariant(tool)),
                                              Q_ARG(QVariant, QVariant(files)));
                socket->disconnectFromServer();
            }
        });
    }

    // A headless screenshot for the documentation and for checking the
    // layout in a build machine: PDF_TOOLKIT_SCREENSHOT=/tmp/home.png
    if (const QByteArray path = qgetenv("PDF_TOOLKIT_SCREENSHOT"); !path.isEmpty()) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        if (!window)
            return 1;
        // PDF_TOOLKIT_WINDOW=729x814, to check a narrow window or a tiled one.
        const QString size = QString::fromLocal8Bit(qgetenv("PDF_TOOLKIT_WINDOW"));
        if (const int x = size.indexOf(QLatin1Char('x')); x > 0) {
            bool width = false, height = false;
            const int w = size.left(x).toInt(&width);
            const int h = size.mid(x + 1).toInt(&height);
            if (width && height)
                window->resize(w, h);
        }
        // Pictures load asynchronously, so the delay can be raised when a
        // screenshot has to show them.
        const int delay = qEnvironmentVariableIntValue("PDF_TOOLKIT_SCREENSHOT_DELAY");
        QTimer::singleShot(delay > 0 ? delay : 600, window, [window, path] {
            window->grabWindow().save(QString::fromLocal8Bit(path));
            QCoreApplication::quit();
        });
    }
    return app.exec();
}
