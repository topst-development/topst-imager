// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "AppLogger.h"

#include <cstdio>
#include <cstdlib>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageLogContext>
#include <QMutex>
#include <QMutexLocker>
#include <QStandardPaths>

namespace {
constexpr qint64 MaximumLogSize = 5 * 1024 * 1024;
constexpr int RetainedLogFiles = 5;

struct LoggerState
{
    QMutex mutex;
    QFile file;
    QString path;
};

LoggerState &state()
{
    static auto *loggerState = new LoggerState;
    return *loggerState;
}

QString severityName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg: return QStringLiteral("DEBUG");
    case QtInfoMsg: return QStringLiteral("INFO");
    case QtWarningMsg: return QStringLiteral("WARN");
    case QtCriticalMsg: return QStringLiteral("ERROR");
    case QtFatalMsg: return QStringLiteral("FATAL");
    }
    return QStringLiteral("UNKNOWN");
}

void rotateLogs(const QString &currentPath)
{
    QFile::remove(currentPath + QStringLiteral(".%1")
                                    .arg(RetainedLogFiles));
    for (int index = RetainedLogFiles - 1; index >= 1; --index) {
        const QString source = currentPath + QStringLiteral(".%1").arg(index);
        const QString target = currentPath + QStringLiteral(".%1").arg(index + 1);
        if (QFile::exists(source)) {
            QFile::remove(target);
            QFile::rename(source, target);
        }
    }
    if (QFile::exists(currentPath)) {
        QFile::remove(currentPath + QStringLiteral(".1"));
        QFile::rename(currentPath, currentPath + QStringLiteral(".1"));
    }
}

bool openLogFile(LoggerState &logger)
{
    logger.file.setFileName(logger.path);
    return logger.file.open(QIODevice::WriteOnly
                            | QIODevice::Append
                            | QIODevice::Text);
}

void messageHandler(QtMsgType type,
                    const QMessageLogContext &context,
                    const QString &message)
{
    const QString line = QStringLiteral("%1 [%2] [%3] %4\n")
        .arg(QDateTime::currentDateTime().toString(
                 QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")),
             severityName(type),
             QString::fromUtf8(context.category
                                   ? context.category : "default"),
             message);
    const QByteArray encoded = line.toUtf8();

    LoggerState &logger = state();
    {
        QMutexLocker locker(&logger.mutex);
        if (!logger.path.isEmpty()) {
            if (!logger.file.isOpen())
                openLogFile(logger);
            if (logger.file.isOpen()
                && logger.file.size() + encoded.size() > MaximumLogSize) {
                logger.file.close();
                rotateLogs(logger.path);
                openLogFile(logger);
            }
            if (logger.file.isOpen()) {
                logger.file.write(encoded);
                logger.file.flush();
            }
        }
    }

    std::fwrite(encoded.constData(), 1,
                static_cast<size_t>(encoded.size()), stderr);
    std::fflush(stderr);
    if (type == QtFatalMsg)
        std::abort();
}
}

namespace AppLogger {

bool initialize()
{
    LoggerState &logger = state();
    QMutexLocker locker(&logger.mutex);
    if (!logger.path.isEmpty())
        return logger.file.isOpen();

    const QString logDirectory = QDir(
        QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation))
        .filePath(QStringLiteral("logs"));
    if (!QDir().mkpath(logDirectory))
        return false;

    logger.path = QDir(logDirectory).filePath(
        QStringLiteral("topst-imager.log"));
    if (QFileInfo(logger.path).size() >= MaximumLogSize)
        rotateLogs(logger.path);
    if (!openLogFile(logger)) {
        logger.path.clear();
        return false;
    }

    qInstallMessageHandler(messageHandler);
    return true;
}

QString currentLogFilePath()
{
    LoggerState &logger = state();
    QMutexLocker locker(&logger.mutex);
    return logger.path;
}

} // namespace AppLogger
