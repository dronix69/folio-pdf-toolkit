#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <memory>

class Runner;
class QTemporaryDir;

// What the window calls: it inspects a file, suggests a name and a folder,
// and runs one operation at a time. Every text it reports is a key in the
// catalogs, so nothing here is written in one language.
class ToolController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)

public:
    explicit ToolController(QObject *parent = nullptr);
    ~ToolController() override;

    bool busy() const { return m_busy; }
    int progress() const { return m_progress; }

    Q_INVOKABLE QVariantMap inspect(const QString &path) const;
    Q_INVOKABLE QString directoryOf(const QString &path) const;
    Q_INVOKABLE QString suggestedName(const QString &tool, const QString &path) const;
    Q_INVOKABLE bool start(const QVariantMap &request);
    Q_INVOKABLE void cancel();

signals:
    void busyChanged();
    void progressChanged();
    void status(const QString &key, const QVariantList &arguments);
    void failed(const QString &key, const QVariantList &arguments);
    void cancelled();
    void completed(const QStringList &paths);

private:
    bool fail(const QString &key, const QVariantList &arguments = {});
    void reset();
    void operationFinished(const QString &error, bool cancelled);
    void setProgress(int percent);

    bool m_busy = false;
    int m_progress = 0;
    QString m_tool;
    QString m_directory;
    QStringList m_inputs;
    QStringList m_temporary;   // produced files, in order
    QStringList m_names;       // the name each should take in the folder
    QList<int> m_expected;     // pages expected per produced file, -1 unknown
    std::unique_ptr<QTemporaryDir> m_temp;
    Runner *m_runner = nullptr;
};
