// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantMap>

class LocalImageManager : public QObject
{
    Q_OBJECT

public:
    explicit LocalImageManager(QObject *parent = nullptr);

    Q_INVOKABLE QVariantMap inspectImage(const QString &deviceId,
                                         const QUrl &fileUrl) const;
};