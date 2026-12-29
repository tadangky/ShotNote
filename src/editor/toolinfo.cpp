#include "editor/toolinfo.h"

#include <QCoreApplication>

QList<ToolInfo> toolInfos()
{
    return {
        {Tool::Select, QCoreApplication::translate("MainWindow", "Select and move"), Qt::Key_V},
        {Tool::Arrow, QCoreApplication::translate("MainWindow", "Arrow"), Qt::Key_A},
        {Tool::Line, QCoreApplication::translate("MainWindow", "Line"), Qt::Key_L},
        {Tool::Rect, QCoreApplication::translate("MainWindow", "Rectangle"), Qt::Key_R},
        {Tool::Ellipse, QCoreApplication::translate("MainWindow", "Ellipse"), Qt::Key_E},
        {Tool::Pen, QCoreApplication::translate("MainWindow", "Pen"), Qt::Key_P},
        {Tool::Highlighter, QCoreApplication::translate("MainWindow", "Highlighter"), Qt::Key_H},
        {Tool::Text, QCoreApplication::translate("MainWindow", "Text note"), Qt::Key_T},
        {Tool::Number, QCoreApplication::translate("MainWindow", "Numbered marker"), Qt::Key_N},
        {Tool::Mosaic, QCoreApplication::translate("MainWindow", "Pixelate"), Qt::Key_M},
        {Tool::Crop, QCoreApplication::translate("MainWindow", "Select and crop"), Qt::Key_C},
    };
}

QStringList annotationColorNames()
{
    return {QCoreApplication::translate("MainWindow", "Red"),
            QCoreApplication::translate("MainWindow", "Orange"),
            QCoreApplication::translate("MainWindow", "Yellow"),
            QCoreApplication::translate("MainWindow", "Green"),
            QCoreApplication::translate("MainWindow", "Blue"),
            QCoreApplication::translate("MainWindow", "Black"),
            QCoreApplication::translate("MainWindow", "White")};
}

QString withShortcut(const QString &text, const QKeySequence &key)
{
    return key.isEmpty() ? text
                         : QStringLiteral("%1 (%2)").arg(text, key.toString(QKeySequence::NativeText));
}
