#include "capture/regionselector.h"

#include "capture/regionbar.h"
#include "editor/canvas.h"
#include "editor/document.h"
#include "ui/theme.h"

#include <QCloseEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

namespace {

constexpr int minDrag = 4;
constexpr int labelPadding = 6;

constexpr int areaMergeKey = 1; // changing the area again is the same undo step

// Clockwise from the top left, corners at even indexes.
QPoint handlePosition(const QRect &r, int index)
{
    const int cx = r.center().x();
    const int cy = r.center().y();
    const QPoint points[] = {r.topLeft(), {cx, r.top()}, r.topRight(), {r.right(), cy},
                             r.bottomRight(), {cx, r.bottom()}, r.bottomLeft(), {r.left(), cy}};
    return points[index];
}

// A widget of its own, so that it lies above the canvas and works at the screen edges.
class AreaHandle : public QWidget
{
public:
    AreaHandle(int index, QWidget *parent) : QWidget(parent)
    {
        constexpr Qt::CursorShape shapes[] = {Qt::SizeFDiagCursor, Qt::SizeVerCursor,
                                              Qt::SizeBDiagCursor, Qt::SizeHorCursor};
        setCursor(shapes[index % 4]);
        resize(Theme::handleSize + 4, Theme::handleSize + 4);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Theme::onAccent);
        p.setBrush(Theme::accent);
        p.drawEllipse(QRectF(rect()).adjusted(2, 2, -2, -2));
    }
};

void drawLabel(QPainter &p, QRect box, const QRect &limits, const QString &text)
{
    box.moveLeft(qBound(limits.left(), box.left(), qMax(limits.left(), limits.right() - box.width())));
    box.moveTop(qBound(limits.top(), box.top(), qMax(limits.top(), limits.bottom() - box.height())));
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::accent);
    p.drawRoundedRect(box, 4, 4);
    p.setPen(Theme::onAccent);
    p.drawText(box, Qt::AlignCenter | Qt::TextWordWrap, text);
}

} // namespace

RegionOverlay::RegionOverlay(const ScreenShot &shot, QWidget *parent)
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint),
      m_image(shot.image)
{
    m_image.setDevicePixelRatio(1);
    setWindowTitle(tr("Select an area"));
    setAttribute(Qt::WA_OpaquePaintEvent);
    setCursor(Qt::CrossCursor);
    if (shot.screen) {
        setScreen(shot.screen);
        setGeometry(shot.screen->geometry());
    }
}

QRect RegionOverlay::selection() const
{
    if (m_canvas)
        return m_canvas->geometry();
    if (!m_start)
        return {};
    const QPoint a(qMin(m_start->x(), m_end.x()), qMin(m_start->y(), m_end.y()));
    const QPoint b(qMax(m_start->x(), m_end.x()), qMax(m_start->y(), m_end.y()));
    return QRect(a, b).intersected(rect());
}

QRect RegionOverlay::toImage(const QRect &area) const
{
    const qreal sx = qreal(m_image.width()) / width();
    const qreal sy = qreal(m_image.height()) / height();
    return QRectF(area.x() * sx, area.y() * sy, area.width() * sx, area.height() * sy)
        .toRect().intersected(m_image.rect());
}

void RegionOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(rect(), m_image);

    const QRect area = selection();
    QPainterPath dim;
    dim.addRect(rect());
    if (!area.isEmpty())
        dim.addRect(area);
    p.fillPath(dim, Theme::overlayDim);

    p.setRenderHint(QPainter::Antialiasing);
    const QFontMetrics fm = p.fontMetrics();
    if (m_locked)
        return;
    if (area.isEmpty() && !m_start) {
        const QString hint = tr("Drag to select an area. Click to take the whole screen. "
                                "Press Esc to cancel.");
        const int maxWidth = qMax(1, width() - 8 * labelPadding);
        QRect box = fm.boundingRect(QRect(0, 0, maxWidth, height()),
                                    Qt::AlignCenter | Qt::TextWordWrap, hint)
                        .adjusted(-2 * labelPadding, -labelPadding, 2 * labelPadding, labelPadding);
        box.moveCenter({width() / 2, height() / 8});
        drawLabel(p, box, rect(), hint);
        return;
    }
    p.setPen(Theme::accent);
    p.setBrush(Qt::NoBrush);
    p.drawRect(area.adjusted(-1, -1, 0, 0)); // around the canvas, not below it
    const QSize size = m_doc ? m_doc->state().crop.size() : toImage(area).size();
    const QString text = !m_message.isEmpty()
        ? m_message : QStringLiteral("%1 × %2").arg(size.width()).arg(size.height());
    const QSize labelSize = fm.size(0, text) + QSize(2 * labelPadding, labelPadding);
    drawLabel(p, {area.topLeft() - QPoint(0, labelSize.height() + 4), labelSize}, rect(), text);
}

void RegionOverlay::lock()
{
    m_locked = true;
    m_start.reset();
    setCursor(Qt::ArrowCursor);
    update();
}

void RegionOverlay::showMessage(const QString &message)
{
    m_message = message;
    update();
}

void RegionOverlay::startEditing(const QRect &area)
{
    m_doc = new Document(this);
    m_doc->setImage(m_image, toImage(area));
    m_canvas = new Canvas(m_doc, this);
    m_canvas->setZoom(qreal(width()) / m_image.width());
    m_canvas->installEventFilter(this);
    for (int i = 0; i < 8; ++i) {
        auto *handle = new AreaHandle(i, this);
        handle->installEventFilter(this);
        m_handles.append(handle);
    }
    m_bar = new RegionBar(m_doc, m_canvas, this);
    connect(m_bar, &RegionBar::copyRequested, this, [this] { emit copyRequested(finishedImage()); });
    connect(m_bar, &RegionBar::saveRequested, this, [this] { emit saveRequested(finishedImage()); });
    connect(m_bar, &RegionBar::cancelRequested, this, &RegionOverlay::cancelled);
    connect(m_bar, &RegionBar::editRequested, this, [this] {
        m_canvas->commitText();
        const DocumentState &state = m_doc->state();
        QList<Annotation> items = state.items;
        for (Annotation &item : items)
            item.points.translate(-state.crop.topLeft());
        emit editRequested(m_doc->image().copy(state.crop), items);
    });
    connect(m_doc, &Document::changed, this, &RegionOverlay::layoutEditing);
    setCursor(Qt::ArrowCursor);
    layoutEditing();
    m_canvas->show();
    for (QWidget *handle : std::as_const(m_handles))
        handle->show();
    m_bar->show();
    m_canvas->setFocus();
    emit editingStarted();
}

void RegionOverlay::stopEditing()
{
    delete m_bar;
    m_bar = nullptr;
    qDeleteAll(m_handles);
    m_handles.clear();
    delete m_canvas;
    m_canvas = nullptr;
    delete m_doc;
    m_doc = nullptr;
    m_message.clear();
    setCursor(Qt::CrossCursor);
    setFocus();
}

void RegionOverlay::layoutEditing()
{
    m_message.clear();
    m_canvas->move((QPointF(m_doc->state().crop.topLeft()) * m_canvas->zoom()).toPoint());
    const QRect area = m_canvas->geometry();
    for (int i = 0; i < m_handles.size(); ++i) {
        QRect box = m_handles.at(i)->rect();
        box.moveCenter(handlePosition(area, i));
        box.moveLeft(qBound(0, box.left(), width() - box.width()));
        box.moveTop(qBound(0, box.top(), height() - box.height()));
        m_handles.at(i)->move(box.topLeft());
    }

    // Below the area, else above it, else inside it.
    const QSize size = m_bar->sizeHint().boundedTo({width(), height()});
    int y = area.bottom() + Theme::barGap;
    if (y + size.height() > height())
        y = area.top() - Theme::barGap - size.height();
    if (y < 0)
        y = height() - size.height() - Theme::barGap;
    const int x = qBound(0, area.right() + 1 - size.width(), width() - size.width());
    m_bar->setGeometry(QRect({x, y}, size));
    update();
}

void RegionOverlay::changeArea(int handle, QPoint moved)
{
    const QRect limits = m_image.rect();
    const QPoint d = (QPointF(moved) / m_canvas->zoom()).toPoint();
    // Edges are used instead of QRect, whose right() is one pixel less.
    int left = m_dragArea.x();
    int top = m_dragArea.y();
    int right = left + m_dragArea.width();
    int bottom = top + m_dragArea.height();
    if (handle < 0) {
        const int dx = qBound(-left, d.x(), limits.width() - right);
        const int dy = qBound(-top, d.y(), limits.height() - bottom);
        left += dx;
        right += dx;
        top += dy;
        bottom += dy;
    } else {
        if (handle == 0 || handle >= 6)
            left = qBound(0, left + d.x(), limits.width());
        else if (handle >= 2 && handle <= 4)
            right = qBound(0, right + d.x(), limits.width());
        if (handle <= 2)
            top = qBound(0, top + d.y(), limits.height());
        else if (handle >= 4 && handle <= 6)
            bottom = qBound(0, bottom + d.y(), limits.height());
    }
    DocumentState next = m_doc->state();
    next.crop = QRect(qMin(left, right), qMin(top, bottom), qAbs(right - left), qAbs(bottom - top));
    if (next.crop.width() >= minDrag && next.crop.height() >= minDrag)
        m_doc->apply(next, tr("Change area"), areaMergeKey);
}

QImage RegionOverlay::finishedImage()
{
    m_canvas->commitText();
    return m_doc->render();
}

bool RegionOverlay::eventFilter(QObject *watched, QEvent *event)
{
    const int handle = int(m_handles.indexOf(qobject_cast<QWidget *>(watched)));
    if (handle < 0 && watched != m_canvas)
        return QWidget::eventFilter(watched, event);
    if (event->type() == QEvent::Wheel) { // zooming would move the canvas off its place
        wheelEvent(static_cast<QWheelEvent *>(event));
        return true;
    }
    if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseMove
        && event->type() != QEvent::MouseButtonRelease) {
        return QWidget::eventFilter(watched, event);
    }
    const auto *mouse = static_cast<QMouseEvent *>(event);
    if (m_dragStart) {
        if (event->type() == QEvent::MouseMove)
            changeArea(handle, mouse->globalPosition().toPoint() - *m_dragStart);
        else if (event->type() == QEvent::MouseButtonRelease && mouse->button() == Qt::LeftButton)
            m_dragStart.reset();
        return true;
    }
    const bool movesArea = handle < 0 && m_canvas->tool() == Tool::Select
        && !(mouse->buttons() & Qt::LeftButton && event->type() == QEvent::MouseMove)
        && m_canvas->isFreeAt(mouse->position());
    if (handle < 0 && !movesArea)
        return QWidget::eventFilter(watched, event);
    if (event->type() == QEvent::MouseMove && movesArea) {
        m_canvas->setCursor(Qt::SizeAllCursor);
        return true;
    }
    if (event->type() == QEvent::MouseButtonPress && mouse->button() == Qt::LeftButton) {
        m_canvas->commitText();
        m_canvas->setFocus();
        m_dragStart = mouse->globalPosition().toPoint();
        m_dragArea = m_doc->state().crop;
        // The canvas also gets a click on a free spot, to drop its own selection.
        return handle >= 0 ? true : QWidget::eventFilter(watched, event);
    }
    return true;
}

void RegionOverlay::mousePressEvent(QMouseEvent *event)
{
    if (m_locked)
        return;
    if (event->button() == Qt::LeftButton) {
        if (m_canvas) {
            m_canvas->commitText();
            if (!m_doc->state().items.isEmpty())
                return; // a stray click must not throw the drawing away
            stopEditing();
        }
        m_start = m_end = event->position().toPoint();
        update();
    } else if (event->button() == Qt::RightButton && !m_canvas) {
        emit cancelled();
    }
}

void RegionOverlay::mouseMoveEvent(QMouseEvent *event)
{
    if (m_start) {
        m_end = event->position().toPoint();
        update();
    }
}

void RegionOverlay::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_start)
        return;
    m_end = event->position().toPoint();
    const QRect area = selection();
    m_start.reset();
    const bool click = area.width() <= minDrag && area.height() <= minDrag;
    startEditing(click ? rect() : area);
}

void RegionOverlay::wheelEvent(QWheelEvent *event)
{
    if (m_bar && event->angleDelta().y())
        m_bar->changeSize(event->angleDelta().y() > 0 ? 1 : -1);
}

void RegionOverlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
        emit cancelled();
    else if (m_canvas && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter))
        emit copyRequested(finishedImage());
    else
        QWidget::keyPressEvent(event);
}

void RegionOverlay::closeEvent(QCloseEvent *event)
{
    emit cancelled(); // Alt+F4
    event->accept();
}

RegionSelector::~RegionSelector()
{
    qDeleteAll(m_overlays);
}

void RegionSelector::start(const QList<ScreenShot> &shots)
{
    for (const ScreenShot &shot : shots) {
        auto *overlay = new RegionOverlay(shot);
        m_overlays.append(overlay);
        connect(overlay, &RegionOverlay::editingStarted, this, [this, overlay] {
            for (RegionOverlay *other : std::as_const(m_overlays)) {
                if (other != overlay)
                    other->lock();
            }
        });
        connect(overlay, &RegionOverlay::copyRequested, this,
                [this, overlay](const QImage &image) { emit copyRequested(image, overlay); });
        connect(overlay, &RegionOverlay::saveRequested, this,
                [this, overlay](const QImage &image) { emit saveRequested(image, overlay); });
        connect(overlay, &RegionOverlay::editRequested, this, &RegionSelector::editRequested);
        connect(overlay, &RegionOverlay::cancelled, this, &RegionSelector::close);
#ifdef Q_OS_MACOS
        overlay->show(); // full screen would animate into a separate space
#else
        overlay->showFullScreen();
#endif
    }
    const QScreen *current = shotAtCursor(shots).screen;
    for (RegionOverlay *overlay : std::as_const(m_overlays)) {
        if (overlay->screen() == current) {
            overlay->raise();
            overlay->activateWindow();
        }
    }
}

void RegionSelector::close()
{
    if (m_done)
        return;
    m_done = true;
    for (RegionOverlay *overlay : std::as_const(m_overlays))
        overlay->hide();
    deleteLater();
    emit closed();
}
