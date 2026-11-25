// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>

#include <memory>

class IDeviceBackend;

class SerialPortManager final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList ports READ ports NOTIFY portsChanged)
    Q_PROPERTY(int selectedPortPosition READ selectedPortPosition
               NOTIFY selectedPortChanged)
    Q_PROPERTY(QString selectedPortName READ selectedPortName
               NOTIFY selectedPortChanged)
    Q_PROPERTY(QString selectedPortNumber READ selectedPortNumber
               NOTIFY selectedPortChanged)
    Q_PROPERTY(bool selectedPortAccessible READ selectedPortAccessible
               NOTIFY selectedPortAccessChanged)
    Q_PROPERTY(bool permissionSetupSupported READ permissionSetupSupported
               CONSTANT)
    Q_PROPERTY(bool permissionOperationBusy READ permissionOperationBusy
               NOTIFY permissionOperationBusyChanged)
    Q_PROPERTY(bool temporaryAccessActive READ temporaryAccessActive
               NOTIFY temporaryAccessChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    enum class DeviceKind { Serial, D3Usb };
    explicit SerialPortManager(QObject *parent = nullptr,
                               DeviceKind kind = DeviceKind::Serial);
    ~SerialPortManager() override;

    QVariantList ports() const;
    int selectedPortPosition() const;
    QString selectedPortName() const;
    QString selectedPortNumber() const;
    bool selectedPortAccessible() const;
    bool permissionSetupSupported() const;
    bool permissionOperationBusy() const;
    bool temporaryAccessActive() const;
    QString errorString() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectPortAt(int position);
    Q_INVOKABLE void grantSelectedPortAccess();
    Q_INVOKABLE void releaseTemporaryAccess();

signals:
    void portsChanged();
    void selectedPortChanged();
    void selectedPortAccessChanged();
    void permissionOperationBusyChanged();
    void temporaryAccessChanged();
    void accessOperationFinished(const QString &operation, bool success,
                                 const QString &details);
    void errorStringChanged();

private:
    enum class AccessOperation { None, Grant, Release };

    QString trustedSystemExecutable(const QString &name) const;
    bool selectedPortIsValidDevice() const;
    void startAccessOperation(AccessOperation operation);
    void finishAccessOperation(bool success, const QString &details);
    void updateSelectedPortAccess();
    void setPermissionOperationBusy(bool busy);
    void clearTemporaryAccess();
    void setErrorString(const QString &message);

    DeviceKind m_kind;
    int m_usbDeviceFd = -1;
    QByteArray m_originalUsbAcl;
    QString m_grantedDeviceIdentity;
    std::unique_ptr<IDeviceBackend> m_backend;
    QVariantList m_ports;
    int m_selectedPortPosition = -1;
    QString m_selectedPortName;
    QString m_selectedPortNumber;
    bool m_selectedPortAccessible = false;
    bool m_permissionOperationBusy = false;
    bool m_temporaryAccessActive = false;
    bool m_releaseRequested = false;
    QString m_grantedPortNumber;
    QString m_grantedUserId;
    AccessOperation m_accessOperation = AccessOperation::None;
    QString m_errorString;
    QProcess m_accessProcess;
    QTimer m_refreshTimer;
};
