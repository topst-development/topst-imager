// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QObject>

class AppSupport : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString logFilePath READ logFilePath CONSTANT)

public:
    explicit AppSupport(QObject *parent = nullptr);

    QString logFilePath() const;

    Q_INVOKABLE bool copyText(const QString &text) const;
    Q_INVOKABLE bool openLogFolder() const;
    Q_INVOKABLE bool openUserGuide() const;
    Q_INVOKABLE bool openCommunity() const;
};
