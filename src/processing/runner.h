#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <functional>

class QProcess;

// Runs a list of steps one after another and reports a percentage for the
// whole list. A step is either a program (qpdf, Ghostscript, img2pdf) or a
// function that runs on a worker thread (the built-in picture writer), so
// the window stays answerable either way.
class Runner : public QObject {
    Q_OBJECT

public:
    // progress(n), stop, error
    using Internal = std::function<bool(const std::function<void(int)> &, const std::atomic<bool> &, QString *)>;

    struct Step {
        QString program;
        QStringList arguments;
        Internal internal;
        int pages = 0;  // lets "Page 3" mean something
    };

    explicit Runner(QObject *parent = nullptr);

    void run(const QList<Step> &steps);
    void cancel();

signals:
    void progress(int percent);
    void finished(const QString &error, bool cancelled);

private:
    void runNext();
    void advance();
    void finish(const QString &error, bool cancelled);
    void parse(const QByteArray &data);
    void reportFraction(double fraction);

    QList<Step> m_steps;
    qsizetype m_index = 0;
    QProcess *m_process = nullptr;
    QByteArray m_buffer;
    double m_fraction = 0;
    std::atomic<bool> m_stop{false};
    bool m_done = false;
};
