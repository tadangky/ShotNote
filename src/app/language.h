#pragma once

#include <QString>

// The language of the interface: "en", "vi", or empty to follow the system.
namespace Language {

QString saved();
void save(const QString &code);
// Open windows get a LanguageChange event.
void apply(const QString &code, const QString &folder = QStringLiteral(":/i18n"));

} // namespace Language
