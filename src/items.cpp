#include "items.h"

#include "catalog.h"
#include "tools.h"

#include <QJsonArray>

QJsonObject pluginItems(const Catalog &catalog, const QVector<DependencyInfo> &dependencies) {
    auto info = [&dependencies](const QString &id) -> const DependencyInfo * {
        for (const DependencyInfo &entry : dependencies)
            if (entry.id == id)
                return &entry;
        return nullptr;
    };

    // The context menu's submenu: every tool is listed, and the ones whose
    // program is missing say so instead of disappearing. Only when nothing
    // at all can run is the submenu withdrawn.
    QJsonArray items;
    bool anyReady = false;
    for (const ToolSpec &spec : toolSpecs()) {
        bool ready = true;
        QString missing;
        for (const QString &need : spec.needs) {
            const DependencyInfo *entry = info(need);
            if (!entry || !entry->available) {
                ready = false;
                missing = entry ? entry->name : need;
                break;
            }
        }
        const QString subtitle = ready ? catalog.text(spec.shortKey)
                                       : catalog.tf(QStringLiteral("Needs %1"), {missing});
        items.append(QJsonObject{
            {QStringLiteral("id"), spec.id},
            {QStringLiteral("name"), catalog.text(spec.nameKey)},
            {QStringLiteral("icon"), spec.icon},
            {QStringLiteral("subtitle"), subtitle},
        });
        anyReady = anyReady || ready;
    }

    QJsonObject answer{{QStringLiteral("items"), items}};
    answer.insert(QStringLiteral("actions"),
                  anyReady ? QJsonArray{QStringLiteral("toolkit")} : QJsonArray());
    return answer;
}
