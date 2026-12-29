#pragma once

#include "editor/annotation.h"

#include <QPixmap>
#include <QWidget>

class Document;
class QPlainTextEdit;

// Shows the document and turns mouse and keyboard input into undoable edits.
class Canvas : public QWidget
{
    Q_OBJECT

public:
    explicit Canvas(Document *doc, QWidget *parent = nullptr);

    Tool tool() const { return m_tool; }
    void setTool(Tool tool);

    // Style for new items; a selected item is changed as well.
    void setColor(const QColor &color);
    void setStroke(int width);
    void setFontSize(int size);

    qreal zoom() const { return m_zoom; }
    void setZoom(qreal zoom);

    int selectedId() const { return m_selectedId; }
    bool isEditingText() const { return m_editor != nullptr; }
    void commitText();
    void deleteSelected();
    bool isFreeAt(QPointF widgetPos) const; // nothing to select or drag there

    // The area chosen with the crop tool. The image changes only in applyCrop().
    QRect cropArea() const { return m_cropArea.toRect(); }
    void applyCrop();
    void cancelCrop();

    QPointF toImage(QPointF widgetPos) const;
    QPointF toWidget(QPointF imagePos) const;

    QSize sizeHint() const override;

signals:
    void toolChangeRequested(Tool tool);
    void selectionChanged(const Annotation *item); // nullptr when nothing is selected
    void zoomChanged(qreal zoom);
    void cropAreaChanged(); // may be empty

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum class Drag { None, Draw, Move, Resize };

    void onDocumentChanged();
    void select(int id);
    int itemAt(QPointF imagePos) const;
    int handleAt(QPointF widgetPos) const;
    void updateCursor(QPointF widgetPos);
    void setCropArea(const QRectF &area);
    int cropHandleAt(QPointF widgetPos) const;
    void dragCrop(QPointF pos);
    void cancelDrag();
    void finishDraw();
    void editText(const Annotation &item);
    void layoutEditor();

    Document *m_doc;
    QPixmap m_pixmap;
    qint64 m_pixmapKey = 0;

    Tool m_tool = Tool::Select;
    QColor m_color;
    int m_stroke;
    int m_fontSize;
    qreal m_zoom = 1;
    int m_selectedId = 0;

    Drag m_drag = Drag::None;
    Annotation m_draft; // item being drawn, moved or resized
    Annotation m_original;
    QPointF m_pressPos;
    int m_handle = -1;

    QRectF m_cropArea; // in image pixels, empty when nothing is chosen
    QRectF m_cropStart; // before the current drag

    QPlainTextEdit *m_editor = nullptr;
    Annotation m_textItem;
};
