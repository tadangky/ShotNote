#include "editor/document.h"

#include <QPainter>
#include <QUndoCommand>

class StateCommand : public QUndoCommand
{
public:
    StateCommand(Document *doc, DocumentState after, const QString &label, int mergeKey)
        : QUndoCommand(label), m_doc(doc), m_before(doc->state()), m_after(std::move(after)),
          m_mergeKey(mergeKey)
    {
    }

    void undo() override { m_doc->setState(m_before); }
    void redo() override { m_doc->setState(m_after); }
    int id() const override { return m_mergeKey; }

    bool mergeWith(const QUndoCommand *other) override
    {
        m_after = static_cast<const StateCommand *>(other)->m_after;
        setObsolete(m_after == m_before);
        return true;
    }

private:
    Document *m_doc;
    DocumentState m_before;
    DocumentState m_after;
    int m_mergeKey;
};

Document::Document(QObject *parent) : QObject(parent) {}

void Document::setImage(const QImage &image, const QRect &crop)
{
    m_image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    m_image.setDevicePixelRatio(1);
    m_undo.clear();
    setState({{}, crop.isEmpty() ? m_image.rect() : crop.intersected(m_image.rect())});
}

const Annotation *Document::find(int id) const
{
    for (const Annotation &a : m_state.items) {
        if (a.id == id)
            return &a;
    }
    return nullptr;
}

void Document::apply(const DocumentState &next, const QString &label, int mergeKey)
{
    if (!isEmpty() && !(next == m_state))
        m_undo.push(new StateCommand(this, next, label, mergeKey));
}

int Document::add(Annotation item, const QString &label)
{
    item.id = ++m_lastId;
    DocumentState next = m_state;
    next.items.append(item);
    apply(next, label);
    return item.id;
}

void Document::replace(const Annotation &item, const QString &label, int mergeKey)
{
    DocumentState next = m_state;
    for (Annotation &a : next.items) {
        if (a.id == item.id)
            a = item;
    }
    apply(next, label, mergeKey);
}

void Document::remove(int id, const QString &label)
{
    DocumentState next = m_state;
    next.items.removeIf([id](const Annotation &a) { return a.id == id; });
    apply(next, label);
}

void Document::restoreOriginal(const QString &label)
{
    apply({{}, m_image.rect()}, label);
}

int Document::nextNumber() const
{
    int last = 0;
    for (const Annotation &a : m_state.items) {
        if (a.kind == Tool::Number)
            last = qMax(last, a.number);
    }
    return last + 1;
}

QImage Document::render() const
{
    if (isEmpty())
        return {};
    QImage out = m_image.copy(m_state.crop);
    QPainter p(&out);
    p.translate(-m_state.crop.topLeft());
    for (const Annotation &a : m_state.items)
        a.paint(p, m_image);
    return out;
}

void Document::setState(const DocumentState &state)
{
    m_state = state;
    emit changed();
}
