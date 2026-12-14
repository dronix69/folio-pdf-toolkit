#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

// One of the five tools, as the window and the plugin's section both see it.
// The text keys are the English strings the catalogs translate.
struct ToolSpec {
    QString id;      // stable across polls: the section's rows and its launch
    QString icon;    // SVG file in the plugin's icons folder
    QString nameKey;
    QString shortKey;
    QStringList needs;  // dependency ids, all of which must be there
};

QVector<ToolSpec> toolSpecs();
