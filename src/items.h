#pragma once

#include "dependencies.h"

#include <QJsonObject>

class Catalog;

// What the plugin's poll prints: the five tools as rows of its section, and
// the actions that work right now. Folio translates the text it reads, but
// an item's name is shown as it is, so the names are translated here.
QJsonObject pluginItems(const Catalog &catalog, const QVector<DependencyInfo> &dependencies);
