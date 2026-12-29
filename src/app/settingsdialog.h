#pragma once

#include "app/hotkeys.h"

#include <QDialog>

class QComboBox;
class QKeySequenceEdit;
class QLabel;

// Shortcuts and language. Saves them itself; the caller applies the language.
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    // Without hotkeys, or where they are not supported, the shortcuts cannot be changed.
    explicit SettingsDialog(Hotkeys *hotkeys, QWidget *parent = nullptr);

    QString language() const;

    void accept() override;
    void reject() override;

protected:
    bool nativeEvent(const QByteArray &type, void *message, qintptr *result) override;

private:
    Hotkeys::Keys keys() const;
    void showError(const QString &message);

    Hotkeys *m_hotkeys; // nullptr when unsupported
    QList<QKeySequenceEdit *> m_edits;
    QComboBox *m_language;
    QLabel *m_error;
};
