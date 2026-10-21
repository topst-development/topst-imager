#include "AppSettings.h"

#include <QStringList>

namespace {
constexpr auto LanguageKey = "ui/language";
constexpr auto DarkModeKey = "ui/darkMode";
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_language(validatedLanguage(
          m_settings.value(QString::fromLatin1(LanguageKey),
                           QStringLiteral("ko")).toString()))
    , m_darkMode(m_settings.value(
          QString::fromLatin1(DarkModeKey), false).toBool())
{
}

QString AppSettings::language() const
{
    return m_language;
}

bool AppSettings::darkMode() const
{
    return m_darkMode;
}

void AppSettings::setLanguage(const QString &language)
{
    const QString validated = validatedLanguage(language);
    if (m_language == validated)
        return;

    m_language = validated;
    m_settings.setValue(QString::fromLatin1(LanguageKey), m_language);
    m_settings.sync();
    emit languageChanged();
}

void AppSettings::setDarkMode(bool darkMode)
{
    if (m_darkMode == darkMode)
        return;

    m_darkMode = darkMode;
    m_settings.setValue(QString::fromLatin1(DarkModeKey), m_darkMode);
    m_settings.sync();
    emit darkModeChanged();
}

QString AppSettings::validatedLanguage(const QString &language)
{
    static const QStringList supported = {
        QStringLiteral("ko"), QStringLiteral("en"),
        QStringLiteral("ja"), QStringLiteral("zh"),
        QStringLiteral("tw")
    };
    return supported.contains(language) ? language : QStringLiteral("ko");
}
