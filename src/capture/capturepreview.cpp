#include "capture/capturepreview.h"

#include "ui/icons.h"
#include "ui/theme.h"

#include <QGridLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QScreen>
#include <QToolButton>

namespace {
constexpr int timeoutMs = 6000;
}

CapturePreview::CapturePreview(const QImage &image, const QString &caption)
    : QFrame(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint
                          | Qt::WindowDoesNotAcceptFocus),
      m_image(image), m_caption(caption)
{
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_MacAlwaysShowToolWindow); // also while another app is active
    setObjectName(QStringLiteral("capturePreview"));
    setFrameShape(QFrame::Box);
    setWindowTitle(tr("New capture"));
    setAccessibleName(caption);
    setCursor(Qt::PointingHandCursor);
    m_timer.setSingleShot(true);
    m_timer.setInterval(timeoutMs);
    connect(&m_timer, &QTimer::timeout, this, &QWidget::close);
}

void CapturePreview::showOn(const QScreen *screen)
{
    const qreal ratio = screen ? screen->devicePixelRatio() : devicePixelRatioF();
    const QSize limit = Theme::previewSize * ratio;
    QImage small = m_image;
    small.setDevicePixelRatio(1);
    if (small.width() > limit.width() || small.height() > limit.height())
        small = small.scaled(limit, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    small.setDevicePixelRatio(ratio);

    auto *picture = new QLabel;
    picture->setPixmap(QPixmap::fromImage(small));
    picture->setAlignment(Qt::AlignCenter);
    picture->setMinimumWidth(Theme::previewSize.width());
    auto *text = new QLabel(m_caption);
    text->setWordWrap(true);
    auto *closeButton = new QToolButton;
    closeButton->setIcon(glyphIcon(Glyph::Close));
    closeButton->setAutoRaise(true);
    closeButton->setToolTip(tr("Close"));
    closeButton->setAccessibleName(closeButton->toolTip());
    closeButton->setCursor(Qt::ArrowCursor);
    connect(closeButton, &QToolButton::clicked, this, &QWidget::close);

    auto *grid = new QGridLayout(this);
    grid->addWidget(picture, 0, 0, 1, 2);
    grid->addWidget(text, 1, 0);
    grid->addWidget(closeButton, 1, 1, Qt::AlignTop);
    grid->setColumnStretch(0, 1);
    grid->setSizeConstraint(QLayout::SetFixedSize);
    adjustSize();

    if (screen) {
        const QRect room = screen->availableGeometry().marginsRemoved(
            {Theme::previewMargin, Theme::previewMargin, Theme::previewMargin, Theme::previewMargin});
        move(room.right() + 1 - width(), room.bottom() + 1 - height());
    }
    show();
    m_timer.start();
}

void CapturePreview::enterEvent(QEnterEvent *event)
{
    m_timer.stop(); // stays as long as the user looks at it
    QFrame::enterEvent(event);
}

void CapturePreview::leaveEvent(QEvent *event)
{
    m_timer.start();
    QFrame::leaveEvent(event);
}

void CapturePreview::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !rect().contains(event->position().toPoint()))
        return;
    const QImage image = m_image;
    close();
    emit clicked(image); // deleted later, in the event loop
}
