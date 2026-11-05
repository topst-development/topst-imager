// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "PackageManager.h"
#include "../security/TrustedUrlPolicy.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QNetworkReply>
#include <QNetworkInformation>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSslConfiguration>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QUrl>

#include <limits>

namespace {
constexpr auto TemporaryDirectoryPattern = "TopstImager-*";
constexpr auto TemporaryDirectoryTemplate = "TopstImager-XXXXXX";
constexpr auto TemporaryLockFileName = ".topst-imager.lock";
constexpr qint64 LegacyDirectoryRetentionSeconds = 24 * 60 * 60;
constexpr int MaximumAutomaticDownloadRetries = 2;
constexpr int DownloadTransferTimeoutMilliseconds = 30000;
constexpr qint64 DiskSpaceSafetyMarginBytes = 128LL * 1024 * 1024;

qint64 saturatedAdd(qint64 left, qint64 right)
{
    left = qMax<qint64>(0, left);
    right = qMax<qint64>(0, right);
    if (left > std::numeric_limits<qint64>::max() - right)
        return std::numeric_limits<qint64>::max();
    return left + right;
}

qint64 withDiskSpaceMargin(qint64 requiredBytes)
{
    if (requiredBytes <= 0)
        return 0;
    return saturatedAdd(requiredBytes, DiskSpaceSafetyMarginBytes);
}

QString formatByteCount(qint64 bytes)
{
    static const char *const units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    double value = static_cast<double>(qMax<qint64>(0, bytes));
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    const int precision = unit == 0 || value >= 10.0 ? 0 : 1;
    return QStringLiteral("%1 %2")
        .arg(QString::number(value, 'f', precision),
             QString::fromLatin1(units[unit]));
}

bool isDiskSpaceError(const QString &message)
{
    return message.contains(QStringLiteral("no space"),
                            Qt::CaseInsensitive)
        || message.contains(QStringLiteral("not enough space"),
                            Qt::CaseInsensitive)
        || message.contains(QStringLiteral("disk full"),
                            Qt::CaseInsensitive);
}
}

PackageManager::PackageManager(QObject *parent)
    : QObject(parent)
{
    cleanupStaleTemporaryDirectories();

    m_downloadRetryTimer.setSingleShot(true);
    connect(&m_downloadRetryTimer, &QTimer::timeout,
            this, &PackageManager::startDownload);

    QNetworkInformation::loadDefaultBackend();
    if (QNetworkInformation *network = QNetworkInformation::instance()) {
        connect(network, &QNetworkInformation::reachabilityChanged,
                this, [this](QNetworkInformation::Reachability reachability) {
            if (reachability == QNetworkInformation::Reachability::Disconnected
                && m_reply && m_busy) {
                handleDownloadFailure(QStringLiteral(
                    "The network connection was lost."));
            }
        });
    }

    m_extractionProgressTimer.setInterval(500);
    connect(&m_extractionProgressTimer, &QTimer::timeout,
            this, [this]() {
        if (m_expectedExtractSize <= 0
            || m_extractProcess.state() == QProcess::NotRunning) {
            return;
        }

        const qint64 extractedBytes = extractedDirectorySize();
        QString diskSpaceError;
        const qint64 remainingBytes = qMax<qint64>(
            0, m_expectedExtractSize - extractedBytes);
        if (!hasEnoughTemporarySpace(
                withDiskSpaceMargin(remainingBytes), &diskSpaceError)) {
            finishWithError(diskSpaceError);
            return;
        }
        const int percent = static_cast<int>(
            qBound<qint64>(
                qint64(0),
                extractedBytes * 100 / m_expectedExtractSize,
                qint64(99)));
        setExtractionProgress(percent);
    });

    connect(&m_extractProcess,
            qOverload<int, QProcess::ExitStatus>(
                &QProcess::finished),
            this,
            [this](int exitCode,
                   QProcess::ExitStatus exitStatus) {
        if (!m_busy)
            return;

        if (exitStatus != QProcess::NormalExit
            || exitCode != 0) {
            const QString details = QString::fromLocal8Bit(
                m_extractProcess.readAllStandardError());
            if (isDiskSpaceError(details)) {
                QString diskSpaceError;
                const qint64 remainingBytes = qMax<qint64>(
                    1, m_expectedExtractSize - extractedDirectorySize());
                hasEnoughTemporarySpace(
                    withDiskSpaceMargin(remainingBytes), &diskSpaceError);
                if (diskSpaceError.isEmpty()) {
                    diskSpaceError = QStringLiteral(
                        "임시 저장 공간이 부족하여 압축 해제를 완료하지 못했습니다.");
                }
                finishWithError(diskSpaceError);
            } else {
                finishWithError(QStringLiteral(
                    "Package extraction failed: %1").arg(details), true);
            }
            return;
        }

        m_extractionProgressTimer.stop();
        setExtractionProgress(100);

        const QString extractedImage =
            findExtractedImage(m_extractPath, m_imageFileName);
        if (extractedImage.isEmpty()) {
            finishWithError(QStringLiteral(
                "Image file was not found after extraction: %1")
                                    .arg(m_imageFileName), true);
            return;
        }

        const QString relativeImage =
            QDir(m_extractPath).relativeFilePath(extractedImage);
        setStatusMessage(QStringLiteral("Package is ready."));
        setBusy(false);
        emit packageReady(
            m_deviceId, m_extractPath, relativeImage);
    });

    connect(&m_extractProcess,
            &QProcess::errorOccurred,
            this,
            [this](QProcess::ProcessError) {
        if (m_busy) {
            finishWithError(QStringLiteral(
                "Cannot start the package extractor: %1")
                                    .arg(m_extractProcess.errorString()), true);
        }
    });
}

PackageManager::~PackageManager()
{
    stopActiveOperations();
    releaseTemporaryDirectory();
}

bool PackageManager::busy() const
{
    return m_busy;
}

int PackageManager::downloadProgress() const
{
    return m_downloadProgress;
}

int PackageManager::extractionProgress() const
{
    return m_extractionProgress;
}

QString PackageManager::statusMessage() const
{
    return m_statusMessage;
}

QString PackageManager::downloadStats() const
{
    return m_downloadStats;
}

bool PackageManager::canRetry() const
{
    return m_canRetry;
}

void PackageManager::preparePackage(
    const QString &deviceId,
    const QVariantMap &osEntry)
{
    if (m_busy) {
        const QString message =
            QStringLiteral("A package operation is already running.");
        emit preparationFailed(message);
        return;
    }

    setCanRetry(false);
    releaseTemporaryDirectory();

    const QUrl downloadUrl(
        osEntry.value(QStringLiteral("download_url")).toString());
    if (!TrustedUrlPolicy::isAllowedPackageUrl(downloadUrl)) {
        finishWithError(QStringLiteral(
            "The package URL is not on the trusted TOPST download host."));
        return;
    }

    m_deviceId = deviceId;
    m_downloadUrl = downloadUrl;
    m_imageFileName =
        osEntry.value(QStringLiteral("image_file")).toString();
    m_expectedDownloadSize =
        osEntry.value(QStringLiteral("download_size")).toLongLong();
    m_expectedExtractSize =
        osEntry.value(QStringLiteral("extract_size")).toLongLong();

    if (m_deviceId.isEmpty() || m_imageFileName.isEmpty()) {
        finishWithError(QStringLiteral(
            "The selected package is missing device_id or image_file."));
        return;
    }

    QString temporaryDirectoryError;
    if (!createTemporaryDirectory(&temporaryDirectoryError)) {
        finishWithError(temporaryDirectoryError);
        return;
    }

    const qint64 requiredBytes = withDiskSpaceMargin(saturatedAdd(
        m_expectedDownloadSize, m_expectedExtractSize));
    QString diskSpaceError;
    if (!hasEnoughTemporarySpace(requiredBytes, &diskSpaceError)) {
        finishWithError(diskSpaceError);
        return;
    }

    m_archivePath =
        QDir(m_temporaryDirectory->path())
            .filePath(QStringLiteral("package.zip"));
    m_partialArchivePath = m_archivePath + QStringLiteral(".part");
    m_extractPath =
        QDir(m_temporaryDirectory->path())
            .filePath(QStringLiteral("extracted"));
    if (!QDir().mkpath(m_extractPath)) {
        finishWithError(QStringLiteral(
            "Cannot create the extraction directory."));
        return;
    }

    m_receivedBytes = 0;
    m_downloadRetryCount = 0;
    setDownloadProgress(0);
    setExtractionProgress(0);
    setDownloadStats(QString());
    setStatusMessage(QStringLiteral("Downloading package..."));
    setBusy(true);

    startDownload();
}

void PackageManager::startDownload()
{
    if (!m_busy || !m_temporaryDirectory || m_downloadUrl.isEmpty())
        return;

    if (m_reply)
        return;

    m_resumeOffset = QFileInfo(m_partialArchivePath).size();
    if (m_expectedDownloadSize > 0
        && m_resumeOffset > m_expectedDownloadSize) {
        QFile::remove(m_partialArchivePath);
        m_resumeOffset = 0;
    }

    const qint64 remainingDownloadBytes = m_expectedDownloadSize > 0
        ? qMax<qint64>(0, m_expectedDownloadSize - m_resumeOffset)
        : 0;
    QString diskSpaceError;
    if (!hasEnoughTemporarySpace(
            withDiskSpaceMargin(saturatedAdd(
                remainingDownloadBytes, m_expectedExtractSize)),
            &diskSpaceError)) {
        finishWithError(diskSpaceError);
        return;
    }

    if (m_expectedDownloadSize > 0
        && m_resumeOffset == m_expectedDownloadSize) {
        QFile::remove(m_archivePath);
        if (!QFile::rename(m_partialArchivePath, m_archivePath)) {
            finishWithError(QStringLiteral(
                "Cannot finalize the downloaded package."), true);
            return;
        }
        setDownloadProgress(100);
        setDownloadStats(QString());
        startExtraction();
        return;
    }

    m_downloadFile = std::make_unique<QFile>(m_partialArchivePath);
    const QIODevice::OpenMode openMode = QIODevice::WriteOnly
        | (m_resumeOffset > 0 ? QIODevice::Append : QIODevice::Truncate);
    if (!m_downloadFile->open(openMode)) {
        finishWithError(QStringLiteral(
            "Cannot create the package download file: %1")
                                .arg(m_downloadFile->errorString()), true);
        return;
    }

    m_receivedBytes = m_resumeOffset;
    m_speedSampleBytes = m_receivedBytes;
    m_speedSampleTimer.restart();
    setStatusMessage(m_resumeOffset > 0
        ? QStringLiteral("Resuming package download...")
        : QStringLiteral("Downloading package..."));

    QNetworkRequest request(m_downloadUrl);
    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::SameOriginRedirectPolicy);
    request.setTransferTimeout(DownloadTransferTimeoutMilliseconds);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("TopstImager/1.0"));
    if (m_resumeOffset > 0) {
        request.setRawHeader(
            QByteArrayLiteral("Range"),
            QByteArrayLiteral("bytes=")
                + QByteArray::number(m_resumeOffset)
                + QByteArrayLiteral("-"));
    }
    QSslConfiguration ssl =
        QSslConfiguration::defaultConfiguration();
    ssl.setProtocol(QSsl::TlsV1_2OrLater);
    request.setSslConfiguration(ssl);

    m_reply = m_networkManager.get(request);
    connect(m_reply, &QNetworkReply::metaDataChanged,
            this, [this]() {
        if (!m_reply)
            return;

        if (m_expectedDownloadSize <= 0) {
            bool contentLengthValid = false;
            const qint64 contentLength = m_reply->header(
                QNetworkRequest::ContentLengthHeader).toLongLong(
                    &contentLengthValid);
            if (contentLengthValid && contentLength > 0) {
                m_expectedDownloadSize = saturatedAdd(
                    m_resumeOffset, contentLength);
            }
        }

        const qint64 remainingDownloadBytes = m_expectedDownloadSize > 0
            ? qMax<qint64>(0, m_expectedDownloadSize - m_receivedBytes)
            : 0;
        QString diskSpaceError;
        if (!hasEnoughTemporarySpace(
                withDiskSpaceMargin(saturatedAdd(
                    remainingDownloadBytes, m_expectedExtractSize)),
                &diskSpaceError)) {
            finishWithError(diskSpaceError);
            return;
        }

        if (m_resumeOffset <= 0)
            return;
        const int status = m_reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 0)
            return;
        if (status == 206) {
            static const QRegularExpression contentRangeExpression(
                QStringLiteral(R"(^bytes\s+(\d+)-)"),
                QRegularExpression::CaseInsensitiveOption);
            const QRegularExpressionMatch match =
                contentRangeExpression.match(QString::fromLatin1(
                    m_reply->rawHeader("Content-Range")));
            if (match.hasMatch()
                && match.captured(1).toLongLong() == m_resumeOffset) {
                return;
            }
        }
        restartDownloadWithoutResume();
    });
    connect(m_reply, &QNetworkReply::readyRead,
            this, [this]() {
        if (!m_reply || !m_downloadFile)
            return;
        const QByteArray chunk = m_reply->readAll();
        writeDownloadChunk(chunk);
    });

    connect(m_reply, &QNetworkReply::downloadProgress,
            this, [this](qint64 received, qint64 total) {
        const qint64 currentBytes = m_resumeOffset + received;
        const qint64 denominator = m_expectedDownloadSize > 0
            ? m_expectedDownloadSize : m_resumeOffset + total;
        if (denominator > 0) {
            const int percent = static_cast<int>(
                qBound<qint64>(
                    qint64(0),
                    currentBytes * 100 / denominator,
                    qint64(100)));
            setDownloadProgress(percent);
        }
        updateDownloadStats(currentBytes);
    });

    connect(m_reply, &QNetworkReply::finished,
            this, [this]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        if (!reply || !m_busy)
            return;

        const QByteArray remaining = reply->readAll();
        if (!remaining.isEmpty() && m_downloadFile) {
            if (!writeDownloadChunk(remaining)) {
                reply->deleteLater();
                return;
            }
        }

        const QNetworkReply::NetworkError networkError =
            reply->error();
        const QString networkErrorText = reply->errorString();
        const QUrl responseUrl = reply->url();
        reply->deleteLater();

        if (networkError != QNetworkReply::NoError) {
            handleDownloadFailure(QStringLiteral(
                "Package download failed: %1").arg(networkErrorText));
            return;
        }

        if (!TrustedUrlPolicy::isAllowedPackageUrl(responseUrl)) {
            finishWithError(QStringLiteral(
                "The package download was redirected to an untrusted host."));
            return;
        }

        if (m_expectedDownloadSize > 0
            && m_receivedBytes != m_expectedDownloadSize) {
            handleDownloadFailure(QStringLiteral(
                "Downloaded size mismatch. Expected %1, received %2.")
                                    .arg(m_expectedDownloadSize)
                                    .arg(m_receivedBytes));
            return;
        }

        setDownloadProgress(100);
        setDownloadStats(QString());
        if (!m_downloadFile || !m_downloadFile->flush()) {
            finishWithError(QStringLiteral(
                "Cannot finalize the downloaded package."), true);
            return;
        }
        m_downloadFile->close();
        m_downloadFile.reset();
        QFile::remove(m_archivePath);
        if (!QFile::rename(m_partialArchivePath, m_archivePath)) {
            finishWithError(QStringLiteral(
                "Cannot finalize the downloaded package."), true);
            return;
        }

        startExtraction();
    });
}

void PackageManager::restartDownloadWithoutResume()
{
    if (!m_reply)
        return;

    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->disconnect(this);
    reply->abort();
    reply->deleteLater();
    if (m_downloadFile)
        m_downloadFile->close();
    m_downloadFile.reset();
    QFile::remove(m_partialArchivePath);
    m_receivedBytes = 0;
    m_resumeOffset = 0;
    QTimer::singleShot(0, this, &PackageManager::startDownload);
}

void PackageManager::handleDownloadFailure(const QString &message)
{
    if (!m_busy)
        return;

    if (m_reply) {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    if (m_downloadFile) {
        m_downloadFile->flush();
        m_downloadFile->close();
    }
    m_downloadFile.reset();

    if (m_downloadRetryCount < MaximumAutomaticDownloadRetries) {
        scheduleDownloadRetry(message);
        return;
    }
    qWarning().noquote() << message;
    finishWithError(QStringLiteral(
        "다운로드가 중단되었습니다.\n"
        "인터넷 연결을 확인한 후 다시 시도해 주세요."));
}

void PackageManager::scheduleDownloadRetry(const QString &message)
{
    ++m_downloadRetryCount;
    const int delayMilliseconds = m_downloadRetryCount == 1 ? 2000 : 5000;
    qWarning().noquote()
        << message
        << QStringLiteral("Retrying download (%1/%2).")
               .arg(m_downloadRetryCount)
               .arg(MaximumAutomaticDownloadRetries);
    setStatusMessage(QStringLiteral(
        "Download interrupted. Retrying (%1/%2)...")
                         .arg(m_downloadRetryCount)
                         .arg(MaximumAutomaticDownloadRetries));
    setDownloadStats(QString());
    m_downloadRetryTimer.start(delayMilliseconds);
}

void PackageManager::updateDownloadStats(qint64 currentBytes)
{
    if (!m_speedSampleTimer.isValid()) {
        m_speedSampleTimer.start();
        m_speedSampleBytes = currentBytes;
        return;
    }

    const qint64 elapsed = m_speedSampleTimer.elapsed();
    if (elapsed < 500)
        return;

    const qint64 bytesSinceSample = currentBytes - m_speedSampleBytes;
    const qint64 bytesPerSecond = elapsed > 0
        ? bytesSinceSample * 1000 / elapsed : 0;
    m_speedSampleTimer.restart();
    m_speedSampleBytes = currentBytes;

    if (bytesPerSecond <= 0) {
        setDownloadStats(QString());
        return;
    }

    double speed = static_cast<double>(bytesPerSecond);
    QString unit = QStringLiteral("B/s");
    if (speed >= 1024.0) {
        speed /= 1024.0;
        unit = QStringLiteral("KB/s");
    }
    if (speed >= 1024.0) {
        speed /= 1024.0;
        unit = QStringLiteral("MB/s");
    }

    QString stats = QStringLiteral("%1 %2")
        .arg(QString::number(speed, 'f', speed >= 10.0 ? 0 : 1), unit);
    if (m_expectedDownloadSize > currentBytes) {
        const qint64 seconds =
            (m_expectedDownloadSize - currentBytes) / bytesPerSecond;
        const qint64 hours = seconds / 3600;
        const qint64 minutes = (seconds % 3600) / 60;
        const qint64 remainingSeconds = seconds % 60;
        const QString eta = hours > 0
            ? QStringLiteral("%1:%2:%3")
                  .arg(hours, 2, 10, QChar('0'))
                  .arg(minutes, 2, 10, QChar('0'))
                  .arg(remainingSeconds, 2, 10, QChar('0'))
            : QStringLiteral("%1:%2")
                  .arg(minutes, 2, 10, QChar('0'))
                  .arg(remainingSeconds, 2, 10, QChar('0'));
        stats += QStringLiteral(" · %1").arg(eta);
    }
    setDownloadStats(stats);
}

bool PackageManager::writeDownloadChunk(const QByteArray &chunk)
{
    if (chunk.isEmpty())
        return true;
    if (!m_downloadFile)
        return false;

    const qint64 remainingDownloadBytes = m_expectedDownloadSize > 0
        ? qMax<qint64>(0, m_expectedDownloadSize - m_receivedBytes)
        : chunk.size();
    QString diskSpaceError;
    if (!hasEnoughTemporarySpace(
            withDiskSpaceMargin(saturatedAdd(
                remainingDownloadBytes, m_expectedExtractSize)),
            &diskSpaceError)) {
        finishWithError(diskSpaceError);
        return false;
    }

    if (m_downloadFile->write(chunk) != chunk.size()) {
        const QString fileError = m_downloadFile->errorString();
        if (!hasEnoughTemporarySpace(
                withDiskSpaceMargin(chunk.size()), &diskSpaceError)) {
            finishWithError(diskSpaceError);
        } else {
            finishWithError(QStringLiteral(
                "Failed to write the downloaded package: %1")
                                    .arg(fileError), true);
        }
        return false;
    }
    m_receivedBytes += chunk.size();
    return true;
}

bool PackageManager::hasEnoughTemporarySpace(
    qint64 requiredBytes,
    QString *errorMessage) const
{
    if (requiredBytes <= 0 || !m_temporaryDirectory)
        return true;

    QStorageInfo storage(m_temporaryDirectory->path());
    storage.refresh();
    if (!storage.isValid() || !storage.isReady())
        return true;

    const qint64 availableBytes = qMax<qint64>(0, storage.bytesAvailable());
    if (availableBytes >= requiredBytes)
        return true;

    if (errorMessage) {
        *errorMessage = QStringLiteral(
            "임시 저장 공간이 부족합니다. 필요: %1, 사용 가능: %2")
                            .arg(formatByteCount(requiredBytes),
                                 formatByteCount(availableBytes));
    }
    return false;
}

void PackageManager::cancel()
{
    if (!m_busy && !m_temporaryDirectory)
        return;

    stopActiveOperations();
    releaseTemporaryDirectory();
    setCanRetry(false);
    setDownloadStats(QString());
    setStatusMessage(QStringLiteral("Package operation canceled."));
}

void PackageManager::retryLastOperation()
{
    if (m_busy || !m_canRetry || !m_temporaryDirectory)
        return;

    setCanRetry(false);
    setBusy(true);
    if (QFileInfo::exists(m_archivePath)) {
        startExtraction();
        return;
    }

    m_downloadRetryCount = 0;
    startDownload();
}

void PackageManager::cleanupPreparedPackage()
{
    if (m_busy || !m_temporaryDirectory)
        return;

    releaseTemporaryDirectory();
    setCanRetry(false);
}

void PackageManager::cleanupStaleTemporaryDirectories()
{
    const QString tempRootPath = QStandardPaths::writableLocation(
        QStandardPaths::TempLocation);
    QDir tempRoot(tempRootPath);
    const QString canonicalRoot = tempRoot.canonicalPath();
    if (canonicalRoot.isEmpty())
        return;

    const QFileInfoList candidates = tempRoot.entryInfoList(
        {QString::fromLatin1(TemporaryDirectoryPattern)},
        QDir::Dirs | QDir::NoDotAndDotDot,
        QDir::Time);
    const QDateTime now = QDateTime::currentDateTimeUtc();
    for (const QFileInfo &candidate : candidates) {
        if (candidate.isSymLink())
            continue;

        QDir candidateDirectory(candidate.absoluteFilePath());
        if (QFileInfo(candidateDirectory.canonicalPath())
                .absoluteDir().canonicalPath() != canonicalRoot) {
            continue;
        }

        const QString lockPath = candidateDirectory.filePath(
            QString::fromLatin1(TemporaryLockFileName));
        if (!QFileInfo::exists(lockPath)) {
            if (candidate.lastModified().toUTC().secsTo(now)
                < LegacyDirectoryRetentionSeconds) {
                continue;
            }
        } else {
            QLockFile lock(lockPath);
            lock.setStaleLockTime(0);
            if (!lock.tryLock(0))
                continue;
            lock.unlock();
        }

        const QString stalePath = candidateDirectory.absolutePath();
        if (!candidateDirectory.removeRecursively()) {
            qWarning() << "Cannot remove stale temporary package directory:"
                       << stalePath;
        }
    }
}

bool PackageManager::createTemporaryDirectory(QString *errorMessage)
{
    const QString tempRoot = QStandardPaths::writableLocation(
        QStandardPaths::TempLocation);
    m_temporaryDirectory = std::make_unique<QTemporaryDir>(
        QDir(tempRoot).filePath(
            QString::fromLatin1(TemporaryDirectoryTemplate)));
    if (!m_temporaryDirectory->isValid()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "Cannot create a temporary work directory.");
        }
        m_temporaryDirectory.reset();
        return false;
    }

    m_temporaryDirectoryLock = std::make_unique<QLockFile>(
        QDir(m_temporaryDirectory->path()).filePath(
            QString::fromLatin1(TemporaryLockFileName)));
    m_temporaryDirectoryLock->setStaleLockTime(0);
    if (!m_temporaryDirectoryLock->tryLock(0)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "Cannot lock the temporary work directory.");
        }
        m_temporaryDirectoryLock.reset();
        m_temporaryDirectory.reset();
        return false;
    }
    return true;
}

void PackageManager::stopActiveOperations()
{
    setBusy(false);
    m_extractionProgressTimer.stop();
    m_downloadRetryTimer.stop();

    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }

    if (m_extractProcess.state() != QProcess::NotRunning) {
        const QSignalBlocker blocker(&m_extractProcess);
        m_extractProcess.kill();
        if (!m_extractProcess.waitForFinished(5000)) {
            qWarning() << "Package extractor did not stop before cleanup.";
        }
    }

    if (m_downloadFile)
        m_downloadFile->close();
    m_downloadFile.reset();
}

void PackageManager::releaseTemporaryDirectory()
{
    m_temporaryDirectoryLock.reset();
    if (m_temporaryDirectory) {
        const QString temporaryPath = m_temporaryDirectory->path();
        if (!m_temporaryDirectory->remove()) {
            qWarning() << "Cannot remove temporary package directory:"
                       << temporaryPath;
        }
        m_temporaryDirectory.reset();
    }
    m_archivePath.clear();
    m_partialArchivePath.clear();
    m_extractPath.clear();
    m_downloadUrl.clear();
}

void PackageManager::startExtraction()
{
    QDir extractionDirectory(m_extractPath);
    if (extractionDirectory.exists()
        && !extractionDirectory.removeRecursively()) {
        finishWithError(QStringLiteral(
            "Cannot clear the extraction directory."), true);
        return;
    }
    if (!QDir().mkpath(m_extractPath)) {
        finishWithError(QStringLiteral(
            "Cannot create the extraction directory."), true);
        return;
    }

    QString diskSpaceError;
    if (!hasEnoughTemporarySpace(
            withDiskSpaceMargin(m_expectedExtractSize),
            &diskSpaceError)) {
        finishWithError(diskSpaceError);
        return;
    }

    setExtractionProgress(0);
    setCanRetry(false);
    setStatusMessage(QStringLiteral("Extracting package..."));
#ifdef Q_OS_WIN
    // Windows 10+ ships bsdtar, which reads zip archives.
    m_extractProcess.setProgram(QStringLiteral("tar.exe"));
    m_extractProcess.setArguments({
        QStringLiteral("-xf"),
        QDir::toNativeSeparators(m_archivePath),
        QStringLiteral("-C"),
        QDir::toNativeSeparators(m_extractPath)
    });
#else
    // GNU tar cannot read zip archives, so use bsdtar or unzip.
    const QString bsdtar = QStandardPaths::findExecutable(
        QStringLiteral("bsdtar"));
    const QString unzip = QStandardPaths::findExecutable(
        QStringLiteral("unzip"));
    if (!bsdtar.isEmpty()) {
        m_extractProcess.setProgram(bsdtar);
        m_extractProcess.setArguments({
            QStringLiteral("-xf"), m_archivePath,
            QStringLiteral("-C"), m_extractPath
        });
    } else if (!unzip.isEmpty()) {
        m_extractProcess.setProgram(unzip);
        m_extractProcess.setArguments({
            QStringLiteral("-q"), QStringLiteral("-o"), m_archivePath,
            QStringLiteral("-d"), m_extractPath
        });
    } else {
        finishWithError(QStringLiteral(
            "Cannot extract the package: install 'unzip' or 'bsdtar'."));
        return;
    }
#endif
    m_extractProcess.start();
    m_extractionProgressTimer.start();
}

void PackageManager::finishWithError(
    const QString &message,
    bool preserveForRetry)
{
    stopActiveOperations();
    if (!preserveForRetry)
        releaseTemporaryDirectory();
    setCanRetry(preserveForRetry && m_temporaryDirectory != nullptr);
    setDownloadStats(QString());
    setStatusMessage(message);
    emit preparationFailed(message);
}

void PackageManager::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void PackageManager::setDownloadProgress(int progress)
{
    progress = qBound(0, progress, 100);
    if (m_downloadProgress == progress)
        return;
    m_downloadProgress = progress;
    emit downloadProgressChanged();
}

void PackageManager::setExtractionProgress(int progress)
{
    progress = qBound(0, progress, 100);
    if (m_extractionProgress == progress)
        return;
    m_extractionProgress = progress;
    emit extractionProgressChanged();
}

void PackageManager::setStatusMessage(
    const QString &message)
{
    if (m_statusMessage == message)
        return;
    m_statusMessage = message;
    emit statusMessageChanged();
}

void PackageManager::setDownloadStats(const QString &stats)
{
    if (m_downloadStats == stats)
        return;
    m_downloadStats = stats;
    emit downloadStatsChanged();
}

void PackageManager::setCanRetry(bool canRetry)
{
    if (m_canRetry == canRetry)
        return;
    m_canRetry = canRetry;
    emit canRetryChanged();
}

QString PackageManager::findExtractedImage(
    const QString &rootPath,
    const QString &configuredPath) const
{
    const QString direct =
        QDir(rootPath).filePath(configuredPath);
    if (QFileInfo::exists(direct))
        return QFileInfo(direct).absoluteFilePath();

    const QString fileName =
        QFileInfo(configuredPath).fileName();
    QDirIterator iterator(
        rootPath,
        QStringList() << fileName,
        QDir::Files,
        QDirIterator::Subdirectories);
    if (iterator.hasNext())
        return QFileInfo(iterator.next()).absoluteFilePath();

    return {};
}



qint64 PackageManager::extractedDirectorySize() const
{
    qint64 total = 0;
    QDirIterator iterator(
        m_extractPath,
        QDir::Files,
        QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        iterator.next();
        total += iterator.fileInfo().size();
    }
    return total;
}
