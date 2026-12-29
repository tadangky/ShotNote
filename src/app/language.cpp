#include "app/language.h"

#include <QCoreApplication>
#include <QLocale>
#include <QPointer>
#include <QSettings>
#include <QTranslator>

namespace {
const QString settingName = QStringLiteral("language");
}

QString Language::saved()
{
    const QString code = QSettings().value(settingName).toString();
    return code == QLatin1String("en") || code == QLatin1String("vi") ? code : QString();
}

void Language::save(const QString &code)
{
    QSettings().setValue(settingName, code);
}

void Language::apply(const QString &code, const QString &folder)
{
    static QPointer<QTranslator> current;
    delete current; // also uninstalls it
    if (code == QLatin1String("en"))
        return; // the language of the source code
    auto *translator = new QTranslator(qApp);
    if (translator->load(code.isEmpty() ? QLocale() : QLocale(code), QStringLiteral("shotnote"),
                         QStringLiteral("_"), folder)) {
        QCoreApplication::installTranslator(translator);
        current = translator;
    } else {
        delete translator;
    }
}
