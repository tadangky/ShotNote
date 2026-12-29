#pragma once

#include "editor/annotation.h"

#include <QKeySequence>
#include <QList>
#include <QStringList>

// Names and keys of the drawing tools, shared by the window and the capture overlay.
struct ToolInfo
{
    Tool tool;
    QString name;
    Qt::Key key;
};

QList<ToolInfo> toolInfos(); // in the order of the toolbar, crop last
QStringList annotationColorNames(); // for Theme::annotationColors()
QString withShortcut(const QString &text, const QKeySequence &key);
