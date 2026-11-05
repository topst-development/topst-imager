// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "AppSupport.h"

#include "../logging/AppLogger.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QFileInfo>
#include <QGuiApplication>
#include <QUrl>

AppSupport::AppSupport(QObject *parent)
    : QObject(parent)
{
}

QString AppSupport::logFilePath() const
{
    return AppLogger::currentLogFilePath();
}

bool AppSupport::copyText(const QString &text) const
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard)
        return false;
    clipboard->setText(text);
    return true;
}

bool AppSupport::openLogFolder() const
{
    const QFileInfo logInfo(logFilePath());
    if (logInfo.absolutePath().isEmpty())
        return false;
    return QDesktopServices::openUrl(
        QUrl::fromLocalFile(logInfo.absolutePath()));
}

bool AppSupport::openUserGuide() const
{
    return QDesktopServices::openUrl(QUrl(QStringLiteral(
        "https://topst.ai/tech/docs?page=Quick+Guide/"
        "TOPST+Imager+User+Guide.md")));
}

bool AppSupport::openCommunity() const
{
    return QDesktopServices::openUrl(
        QUrl(QStringLiteral("https://community.topst.ai/")));
}
