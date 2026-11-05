// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

#include <memory>

class IDeviceBackend;

class DeviceManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList connectedDeviceIds
               READ connectedDeviceIds
               NOTIFY connectedDevicesChanged)
    Q_PROPERTY(QVariantList connectedDevices
               READ connectedDevices
               NOTIFY connectedDevicesChanged)
    Q_PROPERTY(QString errorString
               READ errorString
               NOTIFY errorStringChanged)
    Q_PROPERTY(bool mappingConfigured
               READ mappingConfigured
               NOTIFY mappingConfiguredChanged)

public:
    explicit DeviceManager(const QString &mappingPath = QString(),
                           const QStringList &simulatedDeviceIds = {},
                           QObject *parent = nullptr);
    ~DeviceManager() override;

    QStringList connectedDeviceIds() const;
    QVariantList connectedDevices() const;
    QString errorString() const;
    bool mappingConfigured() const;

    Q_INVOKABLE bool isDeviceConnected(const QString &deviceId) const;
    Q_INVOKABLE void refresh();

signals:
    void connectedDevicesChanged();
    void errorStringChanged();
    void mappingConfiguredChanged();

private:
    struct DeviceMapping {
        QString deviceId;
        QString deviceName;
        QStringList hardwareIds;
        QStringList displayNamePatterns;
        QStringList setupClasses;
    };

    void loadMappings();
    void scheduleMappingReload();
    void setErrorString(const QString &message);

    QString m_mappingPath;
    QStringList m_simulatedDeviceIds;
    QList<DeviceMapping> m_mappings;
    QStringList m_connectedDeviceIds;
    QVariantList m_connectedDevices;
    QString m_errorString;
    bool m_mappingConfigured = false;
    std::unique_ptr<IDeviceBackend> m_backend;
    QFileSystemWatcher m_mappingWatcher;
    QTimer m_mappingReloadTimer;
    QTimer m_scanTimer;
};
