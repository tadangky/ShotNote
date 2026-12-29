#pragma once

#include "editor/annotation.h"

#include <QImage>
#include <QList>
#include <QObject>
#include <QUndoStack>

// Everything the user can change. Copies are cheap: Qt containers share data.
struct DocumentState
{
    QList<Annotation> items; // bottom to top
    QRect crop;

    bool operator==(const DocumentState &o) const { return crop == o.crop && items == o.items; }
};

// The captured image, its annotations and the undo history. The captured
// pixels are never modified: a crop only changes the visible rectangle.
class Document : public QObject
{
    Q_OBJECT

public:
    explicit Document(QObject *parent = nullptr);

    void setImage(const QImage &image, const QRect &crop = {}); // empty: the whole image
    const QImage &image() const { return m_image; }
    bool isEmpty() const { return m_image.isNull(); }

    const DocumentState &state() const { return m_state; }
    const Annotation *find(int id) const;
    QUndoStack *undoStack() { return &m_undo; }

    // Consecutive edits with the same mergeKey (not -1) become one undo step.
    void apply(const DocumentState &next, const QString &label, int mergeKey = -1);
    int add(Annotation item, const QString &label);
    void replace(const Annotation &item, const QString &label, int mergeKey = -1);
    void remove(int id, const QString &label);
    // Back to the captured image: no annotations, no crop. Can be undone.
    void restoreOriginal(const QString &label);
    bool isOriginal() const { return m_state == DocumentState{{}, m_image.rect()}; }

    int nextNumber() const;
    QImage render() const;

signals:
    void changed();

private:
    friend class StateCommand;
    void setState(const DocumentState &state);

    QImage m_image;
    DocumentState m_state;
    QUndoStack m_undo;
    int m_lastId = 0; // never reused, so a stale id cannot match a new item
};
