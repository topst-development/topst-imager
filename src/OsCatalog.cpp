// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "OsCatalog.h"
#include "security/CatalogValidator.h"
#include "security/TrustedUrlPolicy.h"

#include <cmath>
#include <cstdio>

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSslConfiguration>
#include <QUrl>

OsCatalog::OsCatalog(const QString &catalogPath, QObject *parent)
    : QObject(parent)
    , m_catalogPath(catalogPath.isEmpty()
                        ? QStringLiteral(":/data/os-list.json")
                        : QFileInfo(catalogPath).absoluteFilePath())
{
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(150);
    connect(&m_reloadTimer, &QTimer::timeout, this, &OsCatalog::reload);

    if (!m_catalogPath.startsWith(QStringLiteral(":/"))) {
        const QFileInfo catalogInfo(m_catalogPath);
        m_watcher.addPath(catalogInfo.absolutePath());
        if (catalogInfo.exists())
            m_watcher.addPath(m_catalogPath);

        connect(&m_watcher, &QFileSystemWatcher::fileChanged,
                this, &OsCatalog::scheduleReload);
        connect(&m_watcher, &QFileSystemWatcher::directoryChanged,
                this, &OsCatalog::scheduleReload);
    }

    reload();
}

QVariantList OsCatalog::devices() const
{
    return m_devices;
}

QString OsCatalog::errorString() const
{
    return m_errorString;
}

bool OsCatalog::loading() const
{
    return m_loading;
}

QString OsCatalog::sourceUrl() const
{
    return m_sourceUrl;
}

bool OsCatalog::reload()
{
    if (!m_catalogPath.startsWith(QStringLiteral(":/"))
        && QFileInfo::exists(m_catalogPath)
        && !m_watcher.files().contains(m_catalogPath)) {
        m_watcher.addPath(m_catalogPath);
    }

    QFile catalogFile(m_catalogPath);
    if (!catalogFile.open(QIODevice::ReadOnly)) {
        setErrorString(QStringLiteral("Cannot open OS catalog: %1")
                           .arg(catalogFile.errorString()));
        qWarning().noquote() << m_errorString;
        return false;
    }

    const bool applied = applyCatalogData(
        catalogFile.readAll(), m_catalogPath);
    if (applied && !m_catalogPath.startsWith(QStringLiteral(":/"))) {
        const QByteArray pathBytes = m_catalogPath.toUtf8();
        std::fprintf(stderr, "OS catalog reloaded: %s\n",
                     pathBytes.constData());
        std::fflush(stderr);
    }
    return applied;
}

void OsCatalog::refreshFromServer(const QString &url)
{
    const QUrl source(url);
    if (!TrustedUrlPolicy::isAllowedCatalogUrl(source)) {
        setErrorString(QStringLiteral(
            "OS catalog URL must be a JSON file on the trusted TOPST download host."));
        return;
    }

    if (m_reply) {
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }

    setSourceUrl(source.toString());
    setLoading(true);
    setErrorString(QString());

    QNetworkRequest request(source);
    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::SameOriginRedirectPolicy);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("TopstImager/1.0"));
    QSslConfiguration ssl = QSslConfiguration::defaultConfiguration();
    ssl.setProtocol(QSsl::TlsV1_2OrLater);
    request.setSslConfiguration(ssl);

    m_reply = m_networkManager.get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        setLoading(false);

        if (!reply)
            return;

        const QByteArray data = reply->readAll();
        const QNetworkReply::NetworkError networkError = reply->error();
        const QString networkErrorText = reply->errorString();
        const QUrl responseUrl = reply->url();
        reply->deleteLater();

        if (networkError != QNetworkReply::NoError) {
            setErrorString(QStringLiteral(
                "Failed to download OS catalog: %1")
                               .arg(networkErrorText));
            return;
        }

        if (!TrustedUrlPolicy::isAllowedCatalogUrl(responseUrl)) {
            setErrorString(QStringLiteral(
                "The OS catalog was redirected to an untrusted host."));
            return;
        }

        if (!applyCatalogData(data, responseUrl.toString(), true))
            return;

        cacheCatalogData(data);
    });
}

QString OsCatalog::formatBytes(qint64 bytes) const
{
    if (bytes <= 0)
        return QStringLiteral("-");

    static const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int unitIndex = 0;
    while (value >= 1000.0 && unitIndex < 4) {
        value /= 1000.0;
        ++unitIndex;
    }

    const bool isWholeNumber =
        std::abs(value - std::round(value)) < 0.05;
    const int decimals =
        unitIndex == 0 || isWholeNumber ? 0 : 1;
    return QStringLiteral("%1 %2")
        .arg(QString::number(value, 'f', decimals),
             QString::fromLatin1(units[unitIndex]));
}

bool OsCatalog::applyCatalogData(
    const QByteArray &data,
    const QString &sourceDescription,
    bool requireTrustedPackages)
{
    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError
        || !document.isObject()) {
        setErrorString(QStringLiteral(
            "Invalid OS catalog JSON from %1: %2")
                           .arg(sourceDescription,
                                parseError.errorString()));
        qWarning().noquote() << m_errorString;
        return false;
    }

    const QJsonObject rootObject = document.object();
    const QString apiVersion =
        rootObject.value(QStringLiteral("api_version")).toString();
    if (apiVersion != QStringLiteral("1.0")) {
        setErrorString(QStringLiteral(
            "Unsupported OS catalog API version: %1")
                           .arg(apiVersion.isEmpty()
                                    ? QStringLiteral("(missing)")
                                    : apiVersion));
        qWarning().noquote() << m_errorString;
        return false;
    }

    if (!rootObject.value(
            QStringLiteral("last_updated")).isString()) {
        setErrorString(QStringLiteral(
            "OS catalog is missing last_updated."));
        qWarning().noquote() << m_errorString;
        return false;
    }

    const QJsonArray devicesArray =
        rootObject.value(QStringLiteral("devices")).toArray();
    if (devicesArray.isEmpty()) {
        setErrorString(QStringLiteral(
            "OS catalog has no devices."));
        qWarning().noquote() << m_errorString;
        return false;
    }

    if (requireTrustedPackages) {
        QString validationError;
        if (!CatalogValidator::validateTrustedPackages(
                devicesArray, &validationError)) {
            setErrorString(validationError);
            return false;
        }
    }

    const QVariantList nextDevices =
        devicesArray.toVariantList();
    if (nextDevices != m_devices) {
        m_devices = nextDevices;
        emit devicesChanged();
    }

    setErrorString(QString());
    return true;
}

void OsCatalog::cacheCatalogData(const QByteArray &data)
{
    if (m_catalogPath.startsWith(QStringLiteral(":/")))
        return;

    QSaveFile file(m_catalogPath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning().noquote()
            << QStringLiteral("Cannot cache OS catalog: %1")
                   .arg(file.errorString());
        return;
    }

    if (file.write(data) != data.size() || !file.commit()) {
        qWarning().noquote()
            << QStringLiteral("Cannot commit OS catalog cache: %1")
                   .arg(file.errorString());
    }
}

void OsCatalog::scheduleReload()
{
    m_reloadTimer.start();
}

void OsCatalog::setErrorString(const QString &message)
{
    if (m_errorString == message)
        return;

    m_errorString = message;
    emit errorStringChanged();
}

void OsCatalog::setLoading(bool loading)
{
    if (m_loading == loading)
        return;
    m_loading = loading;
    emit loadingChanged();
}

void OsCatalog::setSourceUrl(const QString &url)
{
    if (m_sourceUrl == url)
        return;
    m_sourceUrl = url;
    emit sourceUrlChanged();
}
