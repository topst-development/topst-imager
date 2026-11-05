// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "AppSettings.h"

#include <QStringList>

namespace {
constexpr auto LanguageKey = "ui/language";
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_language(validatedLanguage(
          m_settings.value(QString::fromLatin1(LanguageKey),
                           QStringLiteral("ko")).toString()))
{
}

QString AppSettings::language() const
{
    return m_language;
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

QString AppSettings::validatedLanguage(const QString &language)
{
    static const QStringList supported = {
        QStringLiteral("ko"), QStringLiteral("en"),
        QStringLiteral("ja"), QStringLiteral("zh"),
        QStringLiteral("tw"), QStringLiteral("th"),
        QStringLiteral("de")
    };
    return supported.contains(language) ? language : QStringLiteral("ko");
}
