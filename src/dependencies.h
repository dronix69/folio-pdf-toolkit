#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVector>

// A program the toolkit runs. Folio's `requires` turns a whole plugin off
// when one program is missing, so the plugin declares none of these: each
// tool is offered on its own, and the window says which one is missing and
// how to install it.
struct DependencyInfo {
    QString id;
    QString name;
    QString binary;
    QString package;
    QString version;
    QString install;  // the command for this distribution
    bool available = false;
};

// Blocking probe: one short --version per program, 2 seconds at most each.
QVector<DependencyInfo> probeDependencies();

class Dependencies : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList entries READ entries NOTIFY changed)
    Q_PROPERTY(bool checking READ checking NOTIFY changed)

public:
    explicit Dependencies(QObject *parent = nullptr);

    QVariantList entries() const;
    bool checking() const { return m_checking; }

    Q_INVOKABLE bool available(const QString &id) const;
    Q_INVOKABLE QString installFor(const QString &id) const;
    Q_INVOKABLE void refresh();

    QVector<DependencyInfo> infos() const { return m_infos; }

signals:
    void changed();

private:
    QVector<DependencyInfo> m_infos;
    bool m_checking = false;
};
