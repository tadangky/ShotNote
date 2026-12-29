#include "editor/canvas.h"

#include "editor/document.h"
#include "ui/icons.h"
#include "ui/theme.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>
#include <QWheelEvent>
#include <QtMath>

namespace {

constexpr qreal minZoom = 0.1;
constexpr qreal maxZoom = 8;
constexpr int minDrag = 3;

// Merge keys: edit kind in the high digits, item id in the low ones.
int mergeKey(int editKind, int itemId)
{
    return editKind * 10000000 + itemId;
}

// Reports a change of the word being composed too, so that the editor grows with it.
class NoteEditor : public QPlainTextEdit
{
public:
    using QPlainTextEdit::QPlainTextEdit;

protected:
    void inputMethodEvent(QInputMethodEvent *event) override
    {
        QPlainTextEdit::inputMethodEvent(event);
        emit textChanged();
    }
};

// The text as the user sees it: an input method keeps the word being composed
// outside the document, and toPlainText() leaves it out.
QString visibleText(const QPlainTextEdit *editor)
{
    QString text = editor->toPlainText();
    const QTextBlock block = editor->textCursor().block();
    const QTextLayout *layout = block.layout();
    if (layout && !layout->preeditAreaText().isEmpty())
        text.insert(block.position() + layout->preeditAreaPosition(), layout->preeditAreaText());
    return text;
}

// Corners at even indexes, clockwise from the top left, with the edges between them.
QList<QPointF> cropHandles(const QRectF &r)
{
    const QPointF c = r.center();
    return {r.topLeft(), {c.x(), r.top()}, r.topRight(), {r.right(), c.y()},
            r.bottomRight(), {c.x(), r.bottom()}, r.bottomLeft(), {r.left(), c.y()}};
}

} // namespace

Canvas::Canvas(Document *doc, QWidget *parent)
    : QWidget(parent), m_doc(doc), m_color(Theme::annotationColors().first()),
      m_stroke(Theme::defaultStroke), m_fontSize(Theme::defaultFontSize)
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    connect(doc, &Document::changed, this, &Canvas::onDocumentChanged);
    onDocumentChanged();
}

void Canvas::setTool(Tool tool)
{
    commitText();
    cancelDrag();
    setCropArea({});
    m_tool = tool;
    if (tool != Tool::Select)
        select(0);
    setCursor(tool == Tool::Select ? Qt::ArrowCursor
              : tool == Tool::Text ? Qt::IBeamCursor : Qt::CrossCursor);
}

void Canvas::setColor(const QColor &color)
{
    m_color = color;
    if (m_editor) {
        m_textItem.color = color;
        layoutEditor();
    } else if (const Annotation *selected = m_doc->find(m_selectedId)) {
        Annotation a = *selected;
        a.color = color;
        m_doc->replace(a, tr("Change color"));
    }
}

void Canvas::setStroke(int width)
{
    m_stroke = width;
    if (const Annotation *selected = m_doc->find(m_selectedId)) {
        Annotation a = *selected;
        a.width = width;
        m_doc->replace(a, tr("Change thickness"), mergeKey(1, a.id));
    }
}

void Canvas::setFontSize(int size)
{
    m_fontSize = size;
    if (m_editor) {
        m_textItem.fontSize = size;
        layoutEditor();
    } else if (const Annotation *selected = m_doc->find(m_selectedId)) {
        Annotation a = *selected;
        a.fontSize = size;
        m_doc->replace(a, tr("Change text size"), mergeKey(2, a.id));
    }
}

void Canvas::setZoom(qreal zoom)
{
    zoom = qBound(minZoom, zoom, maxZoom);
    if (qFuzzyCompare(zoom, m_zoom))
        return;
    m_zoom = zoom;
    resize(sizeHint());
    layoutEditor();
    update();
    emit zoomChanged(zoom);
}

QPointF Canvas::toImage(QPointF pos) const
{
    return pos / m_zoom + m_doc->state().crop.topLeft();
}

QPointF Canvas::toWidget(QPointF pos) const
{
    return (pos - m_doc->state().crop.topLeft()) * m_zoom;
}

QSize Canvas::sizeHint() const
{
    if (m_doc->isEmpty())
        return {360, 200};
    return (QSizeF(m_doc->state().crop.size()) * m_zoom).toSize().expandedTo({1, 1});
}

void Canvas::onDocumentChanged()
{
    m_drag = Drag::None;
    setCropArea({});
    if (m_pixmapKey != m_doc->image().cacheKey()) {
        m_pixmapKey = m_doc->image().cacheKey();
        m_pixmap = QPixmap::fromImage(m_doc->image());
    }
    if (m_selectedId && !m_doc->find(m_selectedId))
        select(0);
    else if (m_selectedId)
        emit selectionChanged(m_doc->find(m_selectedId));
    resize(sizeHint());
    layoutEditor();
    update();
}

void Canvas::select(int id)
{
    if (m_selectedId == id)
        return;
    m_selectedId = id;
    emit selectionChanged(m_doc->find(id));
    update();
}

int Canvas::itemAt(QPointF pos) const
{
    const auto &items = m_doc->state().items;
    for (auto it = items.crbegin(); it != items.crend(); ++it) {
        if (it->hitTest(pos, Theme::hitTolerance / m_zoom))
            return it->id;
    }
    return 0;
}

int Canvas::handleAt(QPointF widgetPos) const
{
    const Annotation *a = m_doc->find(m_selectedId);
    if (!a)
        return -1;
    const QPolygonF handles = a->handles();
    for (int i = 0; i < handles.size(); ++i) {
        const QPointF d = toWidget(handles.at(i)) - widgetPos;
        if (qMax(qAbs(d.x()), qAbs(d.y())) <= Theme::handleSize)
            return i;
    }
    return -1;
}

bool Canvas::isFreeAt(QPointF widgetPos) const
{
    return !m_editor && m_drag == Drag::None && handleAt(widgetPos) < 0 && !itemAt(toImage(widgetPos));
}

void Canvas::updateCursor(QPointF widgetPos)
{
    if (m_tool == Tool::Crop) {
        constexpr Qt::CursorShape shapes[] = {Qt::SizeFDiagCursor, Qt::SizeVerCursor,
                                              Qt::SizeBDiagCursor, Qt::SizeHorCursor};
        const int handle = cropHandleAt(widgetPos);
        setCursor(handle >= 0 ? shapes[handle % 4]
                  : m_cropArea.contains(toImage(widgetPos)) ? Qt::SizeAllCursor : Qt::CrossCursor);
        return;
    }
    if (m_tool != Tool::Select)
        return;
    setCursor(handleAt(widgetPos) >= 0 ? Qt::CrossCursor
              : itemAt(toImage(widgetPos)) ? Qt::SizeAllCursor : Qt::ArrowCursor);
}

void Canvas::setCropArea(const QRectF &area)
{
    if (m_cropArea == area)
        return;
    m_cropArea = area;
    update();
    emit cropAreaChanged();
}

int Canvas::cropHandleAt(QPointF widgetPos) const
{
    if (m_cropArea.isEmpty())
        return -1;
    const auto handles = cropHandles(m_cropArea);
    for (int i : {0, 2, 4, 6, 1, 3, 5, 7}) { // corners win when the area is small
        const QPointF d = toWidget(handles.at(i)) - widgetPos;
        if (qMax(qAbs(d.x()), qAbs(d.y())) <= Theme::handleSize)
            return i;
    }
    return -1;
}

void Canvas::dragCrop(QPointF pos)
{
    const QRectF limits = m_doc->state().crop;
    QRectF area = m_cropStart;
    if (m_drag == Drag::Draw) {
        area = QRectF(m_pressPos, pos);
    } else if (m_drag == Drag::Resize) {
        if (m_handle == 0 || m_handle >= 6)
            area.setLeft(pos.x());
        else if (m_handle >= 2 && m_handle <= 4)
            area.setRight(pos.x());
        if (m_handle <= 2)
            area.setTop(pos.y());
        else if (m_handle >= 4 && m_handle <= 6)
            area.setBottom(pos.y());
    } else {
        const QPointF d = pos - m_pressPos;
        area.moveTo(qBound(limits.left(), area.x() + d.x(), limits.right() - area.width()),
                    qBound(limits.top(), area.y() + d.y(), limits.bottom() - area.height()));
    }
    setCropArea(QRectF(area.normalized().toRect()).intersected(limits));
}

void Canvas::applyCrop()
{
    if (m_cropArea.isEmpty() || m_drag != Drag::None)
        return;
    DocumentState next = m_doc->state();
    next.crop = cropArea();
    setCropArea({});
    m_doc->apply(next, tr("Crop"));
    emit toolChangeRequested(Tool::Select);
    setFocus();
}

void Canvas::cancelCrop()
{
    cancelDrag();
    setCropArea({});
    setFocus();
}

void Canvas::cancelDrag()
{
    if (m_tool == Tool::Crop && m_drag != Drag::None)
        setCropArea(m_cropStart);
    m_drag = Drag::None;
    update();
}

void Canvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    if (m_doc->isEmpty()) {
        p.setPen(palette().color(QPalette::PlaceholderText));
        constexpr int iconSide = 48;
        const QRect icon((width() - iconSide) / 2, height() / 2 - iconSide - 8, iconSide, iconSide);
        glyphIcon(Glyph::Region, p.pen().color()).paint(&p, icon);
        p.drawText(QRect(0, height() / 2 + 8, width(), height() / 2 - 8),
                   Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                   tr("Capture the screen or open an image to start annotating."));
        return;
    }

    const QRect crop = m_doc->state().crop;
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform, m_zoom < 2);
    p.scale(m_zoom, m_zoom);
    p.translate(-crop.topLeft());
    p.setClipRect(crop);
    p.drawPixmap(crop, m_pixmap, crop);

    const bool editing = m_drag == Drag::Move || m_drag == Drag::Resize;
    for (const Annotation &a : m_doc->state().items) {
        if (m_editor && a.id == m_textItem.id)
            continue;
        (editing && a.id == m_draft.id ? m_draft : a).paint(p, m_doc->image());
    }
    if (m_drag == Drag::Draw && m_tool != Tool::Crop)
        m_draft.paint(p, m_doc->image());
    p.restore();

    if (!m_cropArea.isEmpty()) {
        const QRectF keep(toWidget(m_cropArea.topLeft()), m_cropArea.size() * m_zoom);
        QPainterPath dim;
        dim.addRect(rect());
        dim.addRect(keep);
        p.fillPath(dim, Theme::overlayDim);
        p.setPen(Theme::accent);
        p.drawRect(keep);
        p.setBrush(Theme::onAccent);
        const qreal s = Theme::handleSize;
        for (const QPointF &h : cropHandles(keep))
            p.drawRect(QRectF(h - QPointF(s / 2, s / 2), QSizeF(s, s)));
        return;
    }

    const Annotation *selected = m_doc->find(m_selectedId);
    if (!selected || m_editor)
        return;
    const Annotation &a = editing ? m_draft : *selected;
    const QRectF box = a.bounds();
    p.setPen(QPen(Theme::accent, 1, Qt::DashLine));
    p.drawRect(QRectF(toWidget(box.topLeft()), box.size() * m_zoom).adjusted(-2, -2, 2, 2));
    p.setPen(Theme::accent);
    p.setBrush(Theme::onAccent);
    const qreal s = Theme::handleSize;
    for (const QPointF &h : a.handles())
        p.drawRect(QRectF(toWidget(h) - QPointF(s / 2, s / 2), QSizeF(s, s)));
}

void Canvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || m_doc->isEmpty())
        return;
    if (m_editor) { // a click outside the note finishes it
        commitText();
        return;
    }
    const QPointF pos = toImage(event->position());
    m_pressPos = pos;

    if (m_tool == Tool::Select) {
        m_handle = handleAt(event->position());
        if (m_handle < 0)
            select(itemAt(pos));
        if (const Annotation *a = m_doc->find(m_selectedId)) {
            m_original = m_draft = *a;
            m_drag = m_handle >= 0 ? Drag::Resize : Drag::Move;
        }
        return;
    }

    if (m_tool == Tool::Crop) {
        m_cropStart = m_cropArea;
        m_handle = cropHandleAt(event->position());
        m_drag = m_handle >= 0 ? Drag::Resize
            : m_cropArea.contains(pos) ? Drag::Move : Drag::Draw;
        if (m_drag == Drag::Draw)
            setCropArea({}); // a click outside drops the old area
        return;
    }

    Annotation a;
    a.kind = m_tool;
    a.color = m_color;
    a.width = m_stroke;
    a.fontSize = m_fontSize;
    a.points = {pos};
    if (m_tool == Tool::Text) {
        const Annotation *existing = m_doc->find(itemAt(pos));
        editText(existing && existing->kind == Tool::Text ? *existing : a);
        return;
    }
    if (m_tool == Tool::Number) {
        a.number = m_doc->nextNumber();
        m_doc->add(a, tr("Add number"));
        return;
    }
    if (!a.isFreehand())
        a.points.append(pos);
    m_draft = a;
    m_drag = Drag::Draw;
    update();
}

void Canvas::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF pos = toImage(event->position());
    const bool constrain = event->modifiers() & Qt::ShiftModifier;
    if (m_tool == Tool::Crop && m_drag != Drag::None) {
        dragCrop(pos);
        return;
    }
    switch (m_drag) {
    case Drag::None:
        updateCursor(event->position());
        return;
    case Drag::Draw:
        if (m_draft.isFreehand())
            m_draft.points.append(pos);
        else
            m_draft.points.last() = constrain
                ? constrainedPoint(m_pressPos, pos, m_draft.isLine()) : pos;
        break;
    case Drag::Move:
        m_draft.points = m_original.points.translated(pos - m_pressPos);
        break;
    case Drag::Resize:
        m_draft = m_original;
        m_draft.moveHandle(m_handle, pos, constrain);
        break;
    }
    update();
}

void Canvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || m_drag == Drag::None)
        return;
    const Drag drag = m_drag;
    m_drag = Drag::None;
    if (m_tool == Tool::Crop) {
        if (qMin(m_cropArea.width(), m_cropArea.height()) < minDrag)
            setCropArea({}); // an accidental click
        updateCursor(event->position());
        return;
    }
    if (drag == Drag::Draw)
        finishDraw();
    else
        m_doc->replace(m_draft, drag == Drag::Move ? tr("Move") : tr("Resize"));
    update();
}

void Canvas::finishDraw()
{
    if (!m_draft.isFreehand()) {
        const QPointF d = (m_draft.points.last() - m_draft.points.first()) * m_zoom;
        if (qMax(qAbs(d.x()), qAbs(d.y())) < minDrag)
            return; // an accidental click
    }
    m_doc->add(m_draft, tr("Draw"));
}

void Canvas::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (m_tool == Tool::Crop && event->button() == Qt::LeftButton
        && m_cropArea.contains(toImage(event->position()))) {
        applyCrop();
        return;
    }
    if (m_tool != Tool::Select) { // quick clicks must still place items
        mousePressEvent(event);
        return;
    }
    const Annotation *a = m_doc->find(itemAt(toImage(event->position())));
    if (event->button() == Qt::LeftButton && a && a->kind == Tool::Text) {
        cancelDrag();
        editText(*a);
    }
}

void Canvas::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier && !m_doc->isEmpty())
        setZoom(m_zoom * std::pow(1.2, event->angleDelta().y() / 120.0));
    else
        event->ignore(); // let the scroll area scroll
}

void Canvas::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        if (m_drag != Drag::None)
            cancelDrag();
        else if (!m_cropArea.isEmpty())
            setCropArea({});
        else if (m_selectedId)
            select(0);
        else
            event->ignore(); // nothing to drop: lets the capture overlay close
        return;
    }
    if (!m_cropArea.isEmpty() && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)) {
        applyCrop();
        return;
    }
    const Annotation *selected = m_doc->find(m_selectedId);
    if (!selected || m_drag != Drag::None) {
        QWidget::keyPressEvent(event);
        return;
    }
    const qreal step = event->modifiers() & Qt::ShiftModifier ? 10 : 1;
    QPointF delta;
    switch (event->key()) {
    case Qt::Key_Delete:
    case Qt::Key_Backspace:
        deleteSelected();
        return;
    case Qt::Key_Left: delta = {-step, 0}; break;
    case Qt::Key_Right: delta = {step, 0}; break;
    case Qt::Key_Up: delta = {0, -step}; break;
    case Qt::Key_Down: delta = {0, step}; break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    Annotation a = *selected;
    a.points.translate(delta);
    m_doc->replace(a, tr("Move"), mergeKey(3, a.id));
}

void Canvas::deleteSelected()
{
    if (m_selectedId && !m_editor)
        m_doc->remove(m_selectedId, tr("Delete"));
}

void Canvas::editText(const Annotation &item)
{
    m_textItem = item;
    m_editor = new NoteEditor(this);
    m_editor->setAccessibleName(tr("Note text"));
    m_editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_editor->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_editor->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_editor->setFrameShape(QFrame::NoFrame);
    m_editor->document()->setDocumentMargin(0);
    m_editor->viewport()->setAutoFillBackground(false);
    m_editor->setPlainText(item.text);
    m_editor->moveCursor(QTextCursor::End);
    m_editor->installEventFilter(this);
    connect(m_editor, &QPlainTextEdit::textChanged, this, &Canvas::layoutEditor);
    layoutEditor();
    m_editor->show();
    m_editor->setFocus();
    update();
}

void Canvas::layoutEditor()
{
    if (!m_editor)
        return;
    Annotation shown = m_textItem;
    shown.fontSize = qMax(1, qRound(m_textItem.fontSize * m_zoom));
    shown.text = visibleText(m_editor) + QLatin1Char('M'); // room for the caret
    m_editor->setFont(shown.font());
    QPalette pal = m_editor->palette();
    pal.setColor(QPalette::Text, shown.color);
    m_editor->setPalette(pal);

    const QPoint topLeft = toWidget(m_textItem.points.first()).toPoint();
    const QSize wanted = shown.bounds().size().toSize() + QSize(shown.fontSize, 4);
    m_editor->setGeometry(QRect(topLeft, wanted));
}

void Canvas::commitText()
{
    if (!m_editor)
        return;
    QPlainTextEdit *editor = m_editor;
    m_editor = nullptr; // hiding the editor sends FocusOut back here
    Annotation item = m_textItem;
    item.text = visibleText(editor);
    editor->hide();
    editor->deleteLater();

    const bool blank = item.text.trimmed().isEmpty();
    if (item.id && blank)
        m_doc->remove(item.id, tr("Delete"));
    else if (item.id)
        m_doc->replace(item, tr("Edit note"));
    else if (!blank)
        m_doc->add(item, tr("Add note"));
    setFocus();
    update();
}

bool Canvas::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_editor) {
        if (event->type() == QEvent::KeyPress) {
            const auto *key = static_cast<QKeyEvent *>(event);
            const bool enter = key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter;
            if (key->key() == Qt::Key_Escape
                || (enter && key->modifiers() & Qt::ControlModifier)) {
                commitText();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}
