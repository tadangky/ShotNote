#include "regionselector.h"

#include "theme.h"

#include <QCloseEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

namespace {

constexpr int minDrag = 4;
constexpr int labelPadding = 6;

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
    if (!m_start) {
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
    p.drawRect(area);
    const QSize size = toImage(area).size();
    const QString text = QStringLiteral("%1 × %2").arg(size.width()).arg(size.height());
    const QSize labelSize = fm.size(0, text) + QSize(2 * labelPadding, labelPadding);
    drawLabel(p, {area.topLeft() - QPoint(0, labelSize.height() + 4), labelSize}, rect(), text);
}

void RegionOverlay::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_start = m_end = event->position().toPoint();
        update();
    } else if (event->button() == Qt::RightButton) {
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
    emit selected(click ? m_image : m_image.copy(toImage(area)));
}

void RegionOverlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
        emit cancelled();
    else
        QWidget::keyPressEvent(event);
}

void RegionOverlay::closeEvent(QCloseEvent *event)
{
    emit cancelled(); // Alt+F4; ignored when a selection was already made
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
        connect(overlay, &RegionOverlay::selected, this, [this](const QImage &image) {
            if (finish())
                emit selected(image);
        });
        connect(overlay, &RegionOverlay::cancelled, this, [this] {
            if (finish())
                emit cancelled();
        });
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

bool RegionSelector::finish()
{
    if (m_done)
        return false;
    m_done = true;
    for (RegionOverlay *overlay : std::as_const(m_overlays))
        overlay->hide();
    deleteLater();
    return true;
}
