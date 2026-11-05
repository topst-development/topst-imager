// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QByteArray>
#include <QNetworkAccessManager>
#include <QElapsedTimer>
#include <QFile>
#include <QLockFile>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

#include <memory>

class QNetworkReply;

class PackageManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int downloadProgress
               READ downloadProgress
               NOTIFY downloadProgressChanged)
    Q_PROPERTY(int extractionProgress
               READ extractionProgress
               NOTIFY extractionProgressChanged)
    Q_PROPERTY(QString statusMessage
               READ statusMessage
               NOTIFY statusMessageChanged)
    Q_PROPERTY(QString downloadStats
               READ downloadStats
               NOTIFY downloadStatsChanged)
    Q_PROPERTY(bool canRetry READ canRetry NOTIFY canRetryChanged)

public:
    explicit PackageManager(QObject *parent = nullptr);
    ~PackageManager() override;

    bool busy() const;
    int downloadProgress() const;
    int extractionProgress() const;
    QString statusMessage() const;
    QString downloadStats() const;
    bool canRetry() const;

    Q_INVOKABLE void preparePackage(const QString &deviceId,
                                    const QVariantMap &osEntry);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void retryLastOperation();
    Q_INVOKABLE void cleanupPreparedPackage();

signals:
    void busyChanged();
    void downloadProgressChanged();
    void extractionProgressChanged();
    void statusMessageChanged();
    void downloadStatsChanged();
    void canRetryChanged();
    void packageReady(const QString &deviceId,
                      const QString &workDirectory,
                      const QString &imageFileName);
    void preparationFailed(const QString &message);

private:
    static void cleanupStaleTemporaryDirectories();
    bool createTemporaryDirectory(QString *errorMessage);
    void startDownload();
    void restartDownloadWithoutResume();
    void handleDownloadFailure(const QString &message);
    void scheduleDownloadRetry(const QString &message);
    void updateDownloadStats(qint64 currentBytes);
    bool writeDownloadChunk(const QByteArray &chunk);
    bool hasEnoughTemporarySpace(qint64 requiredBytes,
                                 QString *errorMessage = nullptr) const;
    void stopActiveOperations();
    void releaseTemporaryDirectory();
    void startExtraction();
    void finishWithError(const QString &message,
                         bool preserveForRetry = false);
    void setBusy(bool busy);
    void setDownloadProgress(int progress);
    void setExtractionProgress(int progress);
    void setStatusMessage(const QString &message);
    void setDownloadStats(const QString &stats);
    void setCanRetry(bool canRetry);
    QString findExtractedImage(const QString &rootPath,
                               const QString &configuredPath) const;
    qint64 extractedDirectorySize() const;

    QNetworkAccessManager m_networkManager;
    QPointer<QNetworkReply> m_reply;
    std::unique_ptr<QFile> m_downloadFile;
    std::unique_ptr<QTemporaryDir> m_temporaryDirectory;
    std::unique_ptr<QLockFile> m_temporaryDirectoryLock;
    QProcess m_extractProcess;
    QTimer m_extractionProgressTimer;
    QTimer m_downloadRetryTimer;
    QElapsedTimer m_speedSampleTimer;
    QUrl m_downloadUrl;
    QString m_deviceId;
    QString m_imageFileName;
    QString m_archivePath;
    QString m_partialArchivePath;
    QString m_extractPath;
    qint64 m_expectedDownloadSize = 0;
    qint64 m_expectedExtractSize = 0;
    qint64 m_receivedBytes = 0;
    qint64 m_resumeOffset = 0;
    qint64 m_speedSampleBytes = 0;
    int m_downloadRetryCount = 0;
    bool m_busy = false;
    bool m_canRetry = false;
    int m_downloadProgress = 0;
    int m_extractionProgress = 0;
    QString m_statusMessage;
    QString m_downloadStats;
};
