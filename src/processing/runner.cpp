#include "runner.h"

#include <QFutureWatcher>
#include <QProcess>
#include <QRegularExpression>
#include <QtConcurrent>

#include <memory>

Runner::Runner(QObject *parent) : QObject(parent) {}

void Runner::run(const QList<Step> &steps) {
    m_steps = steps;
    m_index = 0;
    m_fraction = 0;
    m_stop = false;
    m_done = false;
    emit progress(0);
    runNext();
}

void Runner::cancel() {
    if (m_done)
        return;
    m_stop = true;
    if (m_process && m_process->state() != QProcess::NotRunning)
        m_process->kill();
    // A running internal step notices the flag itself and reports back.
}

void Runner::runNext() {
    if (m_done)
        return;
    if (m_stop) {
        finish({}, true);
        return;
    }
    if (m_index >= m_steps.size()) {
        finish({}, false);
        return;
    }

    const Step step = m_steps.at(m_index);
    if (step.internal) {
        auto error = std::make_shared<QString>();
        auto *watcher = new QFutureWatcher<bool>(this);
        connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher, error] {
            const bool ok = watcher->result();
            watcher->deleteLater();
            if (m_done)
                return;
            if (m_stop) {
                finish({}, true);
            } else if (!ok) {
                finish(error->isEmpty() ? tr("The operation failed.") : *error, false);
            } else {
                advance();
            }
        });
        watcher->setFuture(QtConcurrent::run([this, step, error] {
            return step.internal(
                [this](int percent) {
                    QMetaObject::invokeMethod(
                        this, [this, percent] { reportFraction(percent / 100.0); },
                        Qt::QueuedConnection);
                },
                m_stop, error.get());
        }));
        return;
    }

    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_process, &QProcess::readyRead, this, [this] {
        if (m_process)
            parse(m_process->readAll());
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (m_done)
            return;
        if (error == QProcess::FailedToStart) {
            finish(tr("%1 couldn't be started.").arg(m_steps.at(m_index).program), false);
        }
    });
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int code, QProcess::ExitStatus status) {
                if (m_done)
                    return;
                if (m_process)
                    parse(m_process->readAll());
                if (m_stop) {
                    finish({}, true);
                } else if (status != QProcess::NormalExit || code != 0) {
                    const QString said = QString::fromUtf8(m_buffer).trimmed();
                    finish(said.isEmpty() ? tr("%1 stopped with code %2.")
                                                .arg(m_steps.at(m_index).program)
                                                .arg(code)
                                          : said,
                           false);
                } else {
                    advance();
                }
            });
    m_process->start(step.program, step.arguments);
}

void Runner::advance() {
    if (m_done)
        return;
    ++m_index;
    m_fraction = 0;
    if (m_process) {
        m_process->deleteLater();
        m_process = nullptr;
    }
    m_buffer.clear();
    if (m_index >= m_steps.size())
        emit progress(100);
    runNext();
}

void Runner::parse(const QByteArray &data) {
    // Never grow without bound: a chatty program is cut at 64 KB.
    m_buffer += data.left(65536);
    if (m_buffer.size() > 65536)
        m_buffer = m_buffer.right(65536);

    qsizetype start = 0;
    while (true) {
        const qsizetype end = m_buffer.indexOf('\n', start);
        if (end < 0)
            break;
        const QString line = QString::fromUtf8(m_buffer.mid(start, end - start)).trimmed();
        start = end + 1;

        static const QRegularExpression qpdfProgress(
            QStringLiteral("progress:\\s*(\\d+)\\s*%"));
        static const QRegularExpression ghostscriptPage(QStringLiteral("^Page\\s+(\\d+)$"));
        if (const auto match = qpdfProgress.match(line); match.hasMatch()) {
            reportFraction(match.captured(1).toInt() / 100.0);
        } else if (const auto match = ghostscriptPage.match(line); match.hasMatch()) {
            const int pages = m_steps.value(m_index).pages;
            if (pages > 0)
                reportFraction(qBound(0.0, match.captured(1).toInt() / double(pages), 1.0));
        }
    }
    m_buffer = m_buffer.mid(start);
}

void Runner::reportFraction(double fraction) {
    if (m_steps.isEmpty())
        return;
    m_fraction = qBound(0.0, fraction, 1.0);
    const double overall = (m_index + m_fraction) / double(m_steps.size());
    emit progress(int(overall * 100));
}

void Runner::finish(const QString &error, bool cancelled) {
    if (m_done)
        return;
    m_done = true;
    if (m_process) {
        if (m_process->state() != QProcess::NotRunning) {
            m_process->kill();
            m_process->waitForFinished(1000);
        }
        m_process->deleteLater();
        m_process = nullptr;
    }
    emit finished(error, cancelled);
}
