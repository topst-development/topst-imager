// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "DeviceManager.h"

#include "IDeviceBackend.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QVariantMap>

namespace {

bool wildcardMatches(const QString &value, const QString &pattern)
{
    const QRegularExpression expression(
        QRegularExpression::wildcardToRegularExpression(pattern),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(value).hasMatch();
}

} // namespace

DeviceManager::DeviceManager(const QString &mappingPath,
                             const QStringList &simulatedDeviceIds,
                             QObject *parent)
    : QObject(parent)
    , m_mappingPath(mappingPath.isEmpty()
                        ? QStringLiteral(":/data/device-hardware.json")
                        : QFileInfo(mappingPath).absoluteFilePath())
    , m_simulatedDeviceIds(simulatedDeviceIds)
    , m_backend(createDeviceBackend())
{
    m_mappingReloadTimer.setSingleShot(true);
    m_mappingReloadTimer.setInterval(150);
    connect(&m_mappingReloadTimer, &QTimer::timeout,
            this, &DeviceManager::loadMappings);

    if (!m_mappingPath.startsWith(QStringLiteral(":/"))) {
        const QFileInfo mappingInfo(m_mappingPath);
        m_mappingWatcher.addPath(mappingInfo.absolutePath());
        if (mappingInfo.exists())
            m_mappingWatcher.addPath(m_mappingPath);
        connect(&m_mappingWatcher, &QFileSystemWatcher::fileChanged,
                this, &DeviceManager::scheduleMappingReload);
        connect(&m_mappingWatcher, &QFileSystemWatcher::directoryChanged,
                this, &DeviceManager::scheduleMappingReload);
    }

    m_scanTimer.setInterval(1000);
    connect(&m_scanTimer, &QTimer::timeout,
            this, &DeviceManager::refresh);

    loadMappings();
    refresh();
    m_scanTimer.start();
}

DeviceManager::~DeviceManager() = default;

QStringList DeviceManager::connectedDeviceIds() const
{
    return m_connectedDeviceIds;
}

QVariantList DeviceManager::connectedDevices() const
{
    return m_connectedDevices;
}

QString DeviceManager::errorString() const
{
    return m_errorString;
}

bool DeviceManager::mappingConfigured() const
{
    return m_mappingConfigured;
}

bool DeviceManager::isDeviceConnected(const QString &deviceId) const
{
    return m_connectedDeviceIds.contains(deviceId, Qt::CaseInsensitive);
}

void DeviceManager::refresh()
{
    QString scanError;
    const QList<UsbDeviceInfo> usbDevices = m_backend->scan(&scanError);

    QStringList nextIds;
    QVariantList nextDevices;
    QSet<QString> seenIds;

    for (const DeviceMapping &mapping : m_mappings) {
        QString matchedInstanceId;
        QString matchedDisplayName;

        for (const UsbDeviceInfo &usbDevice : usbDevices) {
            bool matches = false;
            for (const QString &hardwareId : mapping.hardwareIds) {
                if (usbDevice.instanceId.contains(
                        hardwareId, Qt::CaseInsensitive)) {
                    matches = true;
                    break;
                }
            }

            if (!matches) {
                const bool classMatches =
                    mapping.setupClasses.isEmpty()
                    || mapping.setupClasses.contains(
                        usbDevice.setupClass,
                        Qt::CaseInsensitive);
                if (classMatches) {
                    for (const QString &displayPattern
                         : mapping.displayNamePatterns) {
                        if (wildcardMatches(
                                usbDevice.displayName,
                                displayPattern)) {
                            matches = true;
                            break;
                        }
                    }
                }
            }

            if (matches) {
                matchedInstanceId = usbDevice.instanceId;
                matchedDisplayName = usbDevice.displayName;
                break;
            }
        }

        const bool simulated = m_simulatedDeviceIds.contains(
            mapping.deviceId, Qt::CaseInsensitive);
        if (matchedInstanceId.isEmpty() && !simulated)
            continue;

        const QString key = mapping.deviceId.toLower();
        if (seenIds.contains(key))
            continue;
        seenIds.insert(key);

        nextIds.append(mapping.deviceId);
        QVariantMap device;
        device.insert(QStringLiteral("device_id"), mapping.deviceId);
        device.insert(QStringLiteral("device_name"), mapping.deviceName);
        device.insert(QStringLiteral("instance_id"),
                      simulated
                          ? QStringLiteral("SIMULATED")
                          : matchedInstanceId);
        device.insert(QStringLiteral("usb_name"), matchedDisplayName);
        device.insert(QStringLiteral("simulated"), simulated);
        nextDevices.append(device);
    }

    if (nextIds != m_connectedDeviceIds
        || nextDevices != m_connectedDevices) {
        m_connectedDeviceIds = nextIds;
        m_connectedDevices = nextDevices;
        emit connectedDevicesChanged();
    }

    if (!scanError.isEmpty() && m_simulatedDeviceIds.isEmpty())
        setErrorString(scanError);
    else if (!m_mappingConfigured && m_simulatedDeviceIds.isEmpty())
        setErrorString(QStringLiteral(
            "USB device mappings are not configured."));
    else
        setErrorString(QString());
}

void DeviceManager::loadMappings()
{
    if (!m_mappingPath.startsWith(QStringLiteral(":/"))
        && QFileInfo::exists(m_mappingPath)
        && !m_mappingWatcher.files().contains(m_mappingPath)) {
        m_mappingWatcher.addPath(m_mappingPath);
    }

    QFile file(m_mappingPath);
    if (!file.open(QIODevice::ReadOnly)) {
        setErrorString(QStringLiteral(
            "Cannot open device mapping file: %1").arg(file.errorString()));
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError
        || !document.isObject()) {
        setErrorString(QStringLiteral(
            "Invalid device mapping JSON: %1")
                           .arg(parseError.errorString()));
        return;
    }

    QList<DeviceMapping> mappings;
    bool configured = false;
    const QJsonArray devices =
        document.object().value(QStringLiteral("devices")).toArray();
    for (const QJsonValue &value : devices) {
        const QJsonObject baseObject = value.toObject();
        // Keys under "platforms.<windows|linux>" extend the shared keys, as
        // USB driver names and hardware IDs differ between operating systems.
        const QJsonObject platformObject = baseObject
            .value(QStringLiteral("platforms")).toObject()
            .value(devicePlatformKey()).toObject();
        const auto merged = [&baseObject, &platformObject](const QString &key) {
            QJsonArray result = baseObject.value(key).toArray();
            const QJsonArray extra = platformObject.value(key).toArray();
            for (const QJsonValue &item : extra)
                result.append(item);
            return result;
        };
        const QJsonObject &object = baseObject;
        DeviceMapping mapping;
        mapping.deviceId =
            object.value(QStringLiteral("device_id")).toString();
        mapping.deviceName =
            object.value(QStringLiteral("device_name")).toString();

        const QJsonArray ids =
            merged(QStringLiteral("hardware_ids"));
        for (const QJsonValue &id : ids) {
            const QString pattern = id.toString().trimmed();
            if (!pattern.isEmpty()) {
                mapping.hardwareIds.append(pattern);
                configured = true;
            }
        }

        const QJsonArray displayNames =
            merged(QStringLiteral("display_name_patterns"));
        for (const QJsonValue &displayName : displayNames) {
            const QString pattern =
                displayName.toString().trimmed();
            if (!pattern.isEmpty()) {
                mapping.displayNamePatterns.append(pattern);
                configured = true;
            }
        }

        const QJsonArray setupClasses =
            merged(QStringLiteral("setup_classes"));
        for (const QJsonValue &setupClass : setupClasses) {
            const QString className =
                setupClass.toString().trimmed();
            if (!className.isEmpty())
                mapping.setupClasses.append(className);
        }

        if (!mapping.deviceId.isEmpty())
            mappings.append(mapping);
    }

    m_mappings = mappings;
    if (m_mappingConfigured != configured) {
        m_mappingConfigured = configured;
        emit mappingConfiguredChanged();
    }

    refresh();
}

void DeviceManager::scheduleMappingReload()
{
    m_mappingReloadTimer.start();
}

void DeviceManager::setErrorString(const QString &message)
{
    if (m_errorString == message)
        return;
    m_errorString = message;
    emit errorStringChanged();
}
