// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QObject>
#include <QSettings>

class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage
               NOTIFY languageChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    QString language() const;

public slots:
    void setLanguage(const QString &language);

signals:
    void languageChanged();

private:
    static QString validatedLanguage(const QString &language);

    QSettings m_settings;
    QString m_language;
};
