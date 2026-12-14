#include "dependencies.h"

#include <QFile>
#include <QFutureWatcher>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QtConcurrent>

namespace {

const QVector<DependencyInfo> &specs() {
    static const QVector<DependencyInfo> list{
        {QStringLiteral("qpdf"), QStringLiteral("qpdf"), QStringLiteral("qpdf"),
         QStringLiteral("qpdf"), {}, {}, false},
        {QStringLiteral("ghostscript"), QStringLiteral("Ghostscript"), QStringLiteral("gs"),
         QStringLiteral("ghostscript"), {}, {}, false},
        {QStringLiteral("img2pdf"), QStringLiteral("img2pdf"), QStringLiteral("img2pdf"),
         QStringLiteral("img2pdf"), {}, {}, false},
    };
    return list;
}

// "qpdf version 12.4.2", "10.08.0" and "img2pdf 0.6.3" all name a version
// the same way.
QString firstVersion(const QString &output) {
    static const QRegularExpression number(QStringLiteral("(\\d+\\.\\d+(?:\\.\\d+)?)"));
    const auto match = number.match(output);
    return match.hasMatch() ? match.captured(1) : QString();
}

// What the person would type to install this package here.
QString installCommand(const QString &package) {
    QFile release(QStringLiteral("/etc/os-release"));
    QString family;
    if (release.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromUtf8(release.readAll());
        const QRegularExpression id(QStringLiteral("^ID(?:_LIKE)?=(.*)$"),
                                   QRegularExpression::MultilineOption);
        for (auto it = id.globalMatch(text); it.hasNext();)
            family += it.next().captured(1).toLower();
    }
    if (family.contains(QStringLiteral("arch")))
        return QStringLiteral("sudo pacman -S ") + package;
    return QStringLiteral("sudo apt install ") + package;
}

}  // namespace

QVector<DependencyInfo> probeDependencies() {
    QVector<DependencyInfo> checked = specs();
    for (DependencyInfo &info : checked) {
        info.install = installCommand(info.package);
        const QString program = QStandardPaths::findExecutable(info.binary);
        info.available = !program.isEmpty();
        if (!info.available)
            continue;
        QProcess process;
        process.start(program, {QStringLiteral("--version")});
        if (!process.waitForFinished(2000))
            continue;
        info.version = firstVersion(QString::fromUtf8(process.readAllStandardOutput()
                                                      + process.readAllStandardError()));
    }
    return checked;
}

Dependencies::Dependencies(QObject *parent) : QObject(parent) {}

QVariantList Dependencies::entries() const {
    QVariantList list;
    for (const DependencyInfo &info : m_infos) {
        list << QVariantMap{{QStringLiteral("id"), info.id},
                            {QStringLiteral("name"), info.name},
                            {QStringLiteral("available"), info.available},
                            {QStringLiteral("version"), info.version},
                            {QStringLiteral("install"), info.install}};
    }
    return list;
}

bool Dependencies::available(const QString &id) const {
    for (const DependencyInfo &info : m_infos)
        if (info.id == id)
            return info.available;
    return false;
}

QString Dependencies::installFor(const QString &id) const {
    for (const DependencyInfo &info : m_infos)
        if (info.id == id)
            return info.install;
    return {};
}

void Dependencies::refresh() {
    if (m_checking)
        return;
    m_checking = true;
    emit changed();

    auto *watcher = new QFutureWatcher<QVector<DependencyInfo>>(this);
    connect(watcher, &QFutureWatcher<QVector<DependencyInfo>>::finished, this, [this, watcher] {
        m_infos = watcher->result();
        watcher->deleteLater();
        m_checking = false;
        emit changed();
    });
    // Probing runs four processes at most; doing it here would still hold
    // the first frame of the window.
    watcher->setFuture(QtConcurrent::run(probeDependencies));
}
