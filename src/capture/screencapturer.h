#pragma once

#include <QImage>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QScreen>

struct ScreenShot
{
    QPointer<QScreen> screen;
    QImage image; // device pixels
};

// Takes one picture of every screen. Emits exactly one signal per capture().
class ScreenCapturer : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    virtual void capture();

signals:
    void captured(const QList<ScreenShot> &shots);
    void chosen(const QImage &image); // the user already picked the area in the desktop's tool
    void failed(const QString &message); // empty when the user declined
};

// Cuts a picture of the whole desktop into one picture per screen.
QList<ScreenShot> splitDesktop(const QImage &desktop);

// The picture of the screen under the mouse pointer.
ScreenShot shotAtCursor(const QList<ScreenShot> &shots);
