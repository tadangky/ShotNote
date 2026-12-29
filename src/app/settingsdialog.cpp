#include "app/settingsdialog.h"

#include "app/language.h"
#include "app/permissions.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {

// Records one key. Esc and Enter still work for the window, Backspace clears.
class ShortcutEdit : public QKeySequenceEdit
{
public:
    ShortcutEdit()
    {
        setMaximumSequenceLength(1);
        setClearButtonEnabled(true);
    }

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->modifiers() == Qt::NoModifier || event->modifiers() == Qt::KeypadModifier) {
            switch (event->key()) {
            case Qt::Key_Escape:
            case Qt::Key_Return:
            case Qt::Key_Enter:
                event->ignore();
                return;
            case Qt::Key_Backspace:
            case Qt::Key_Delete:
                clear();
                return;
            default:
                break;
            }
        }
        QKeySequenceEdit::keyPressEvent(event);
    }
};

} // namespace

SettingsDialog::SettingsDialog(Hotkeys *hotkeys, QWidget *parent)
    : QDialog(parent), m_hotkeys(hotkeys && hotkeys->isSupported() ? hotkeys : nullptr),
      m_language(new QComboBox), m_error(new QLabel)
{
    setWindowTitle(tr("Settings"));
    auto *form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);

    m_language->setObjectName(QStringLiteral("language"));
    m_language->addItem(tr("Same as the system"), QString());
    m_language->addItem(QStringLiteral("English"), QStringLiteral("en"));
    m_language->addItem(QStringLiteral("Tiếng Việt"), QStringLiteral("vi"));
    m_language->setCurrentIndex(qMax(0, m_language->findData(Language::saved())));
    form->addRow(tr("Language:"), m_language);

    const QStringList names{tr("Capture area:"), tr("Capture area, second shortcut:"), tr("Capture screen:")};
    Q_ASSERT(names.size() == Hotkeys::SlotCount);
    const Hotkeys::Keys current = Hotkeys::saved();
    for (int slot = 0; slot < Hotkeys::SlotCount; ++slot) {
        auto *edit = new ShortcutEdit;
        edit->setEnabled(m_hotkeys);
        if (m_hotkeys)
            edit->setKeySequence(current.at(slot));
        connect(edit, &QKeySequenceEdit::keySequenceChanged, m_error, &QWidget::hide);
        form->addRow(names.at(slot), edit);
        m_edits.append(edit);
    }

    if (Permissions::screenRecordingNeeded()) {
        const bool allowed = Permissions::screenRecordingAllowed();
        auto *status = new QLabel(allowed ? tr("Allowed") : tr("Not allowed"));
        status->setObjectName(QStringLiteral("screenRecording"));
        auto *open = new QPushButton(tr("Open System Settings"));
        open->setAutoDefault(false);
        connect(open, &QPushButton::clicked, this, [] { Permissions::openScreenRecordingSettings(); });
        auto *row = new QHBoxLayout;
        row->addWidget(status, 1);
        row->addWidget(open);
        form->addRow(tr("Screen recording:"), row);
        if (!allowed) {
            auto *note = new QLabel(tr("Turn on ShotNote in the list, then restart the app."));
            note->setWordWrap(true);
            form->addRow(note);
        }
    }

    auto *hint = new QLabel(
        m_hotkeys ? tr("Click a field and press the new shortcut. They work from anywhere while the app is running.")
                  : tr("On this system, bind a key to \"shotnote --region\" or \"shotnote --screen\" in the "
                       "system settings."));
    hint->setWordWrap(true);
    m_error->setObjectName(QStringLiteral("error"));
    m_error->setWordWrap(true);
    QFont bold = m_error->font();
    bold.setBold(true);
    m_error->setFont(bold);
    m_error->hide();

    // Qt brings no Vietnamese texts for its standard buttons.
    auto *buttons = new QDialogButtonBox;
    auto *ok = buttons->addButton(tr("Save"), QDialogButtonBox::AcceptRole);
    ok->setDefault(true);
    buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
    if (m_hotkeys) {
        auto *reset = buttons->addButton(tr("Default shortcuts"), QDialogButtonBox::ResetRole);
        reset->setAutoDefault(false);
        connect(reset, &QPushButton::clicked, this, [this] {
            const Hotkeys::Keys keys = Hotkeys::defaults();
            for (int slot = 0; slot < Hotkeys::SlotCount; ++slot)
                m_edits.at(slot)->setKeySequence(keys.at(slot));
        });
        m_hotkeys->suspend(); // an active shortcut would not reach the fields
    }

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(m_error);
    layout->addStretch();
    layout->addWidget(buttons);
    m_language->setFocus();
}

QString SettingsDialog::language() const
{
    return m_language->currentData().toString();
}

Hotkeys::Keys SettingsDialog::keys() const
{
    Hotkeys::Keys keys;
    for (const QKeySequenceEdit *edit : m_edits)
        keys.append(edit->keySequence());
    return keys;
}

void SettingsDialog::showError(const QString &message)
{
    m_error->setText(message);
    m_error->show();
}

void SettingsDialog::accept()
{
    if (m_hotkeys) {
        const Hotkeys::Keys wanted = keys();
        const Hotkeys::Keys old = Hotkeys::saved();
        for (int slot = 0; slot < Hotkeys::SlotCount; ++slot) {
            const QKeySequence &key = wanted.at(slot);
            if (key.isEmpty())
                continue;
            const QString name = key.toString(QKeySequence::NativeText);
            if (!Hotkeys::isUsable(key)) {
#ifdef Q_OS_MACOS
                showError(tr("%1 cannot be used. Add Command, Option or Control, or choose another key.")
                              .arg(name));
#else
                showError(tr("%1 cannot be used. Add Ctrl or Alt, or choose another key.").arg(name));
#endif
                return;
            }
            if (wanted.indexOf(key) != slot) {
                showError(tr("%1 is used twice.").arg(name));
                return;
            }
        }
        // A key that was already taken before must not block other changes.
        const Hotkeys::Keys taken = m_hotkeys->apply(wanted);
        for (const QKeySequence &key : taken) {
            if (!old.contains(key)) {
                m_hotkeys->suspend();
                showError(tr("%1 is used by another program. Choose another shortcut.")
                              .arg(key.toString(QKeySequence::NativeText)));
                return;
            }
        }
        if (wanted != old)
            Hotkeys::save(wanted);
    }
    Language::save(language());
    QSettings settings;
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        if (m_hotkeys)
            m_hotkeys->suspend();
        showError(tr("The settings could not be saved."));
        return;
    }
    QDialog::accept();
}

void SettingsDialog::reject()
{
    if (m_hotkeys)
        m_hotkeys->registerAll();
    QDialog::reject();
}

bool SettingsDialog::nativeEvent(const QByteArray &type, void *message, qintptr *result)
{
#ifdef Q_OS_WIN
    // Windows reports only the release of Print Screen, which Qt then ignores.
    const MSG *msg = static_cast<const MSG *>(message);
    if ((msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP) && msg->wParam == VK_SNAPSHOT) {
        if (auto *edit = qobject_cast<QKeySequenceEdit *>(focusWidget())) {
            edit->setKeySequence(QKeySequence(
                QKeyCombination(QGuiApplication::queryKeyboardModifiers(), Qt::Key_Print)));
            return true;
        }
    }
#endif
    return QDialog::nativeEvent(type, message, result);
}
