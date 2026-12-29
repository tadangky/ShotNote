#pragma once

#include "editor/annotation.h"

#include <QToolBar>

class Canvas;
class Document;
class QActionGroup;
class QSpinBox;
class QToolButton;

// The tools next to a selected area, before the picture is copied or saved.
class RegionBar : public QToolBar
{
    Q_OBJECT

public:
    RegionBar(Document *doc, Canvas *canvas, QWidget *parent);

    void changeSize(int steps); // thickness or text size, whichever the tool uses

signals:
    void copyRequested();
    void saveRequested();
    void editRequested(); // in the window of the app
    void cancelRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void selectTool(Tool tool);
    void setColor(const QColor &color);
    void showSize(const Annotation *selected);

    Canvas *m_canvas;
    QActionGroup *m_tools;
    QToolButton *m_color;
    QSpinBox *m_size;
    bool m_sizeIsText = false;
};
