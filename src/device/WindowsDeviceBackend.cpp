// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "WindowsDeviceBackend.h"

#include <QRegularExpression>
#include <QSet>

#include <windows.h>
#include <setupapi.h>

namespace {

QString deviceProperty(HDEVINFO deviceInfoSet,
                       SP_DEVINFO_DATA *deviceInfo,
                       DWORD property)
{
    wchar_t buffer[1024] = {};
    DWORD requiredSize = 0;
    if (!SetupDiGetDeviceRegistryPropertyW(
            deviceInfoSet,
            deviceInfo,
            property,
            nullptr,
            reinterpret_cast<PBYTE>(buffer),
            sizeof(buffer),
            &requiredSize)) {
        return {};
    }

    return QString::fromWCharArray(buffer);
}

} // namespace

QList<UsbDeviceInfo> WindowsDeviceBackend::scan(QString *errorMessage)
{
    QList<UsbDeviceInfo> devices;
    HDEVINFO deviceInfoSet = SetupDiGetClassDevsW(
        nullptr,
        L"USB",
        nullptr,
        DIGCF_ALLCLASSES | DIGCF_PRESENT);

    if (deviceInfoSet == INVALID_HANDLE_VALUE) {
        if (errorMessage)
            *errorMessage = QStringLiteral("SetupDiGetClassDevsW failed: %1")
                                .arg(GetLastError());
        return devices;
    }

    SP_DEVINFO_DATA deviceInfo = {};
    deviceInfo.cbSize = sizeof(deviceInfo);

    for (DWORD index = 0;
         SetupDiEnumDeviceInfo(deviceInfoSet, index, &deviceInfo);
         ++index) {
        wchar_t instanceId[4096] = {};
        if (!SetupDiGetDeviceInstanceIdW(
                deviceInfoSet,
                &deviceInfo,
                instanceId,
                static_cast<DWORD>(std::size(instanceId)),
                nullptr)) {
            continue;
        }

        QString displayName =
            deviceProperty(deviceInfoSet, &deviceInfo, SPDRP_FRIENDLYNAME);
        if (displayName.isEmpty()) {
            displayName =
                deviceProperty(deviceInfoSet, &deviceInfo, SPDRP_DEVICEDESC);
        }

        const QString setupClass =
            deviceProperty(deviceInfoSet, &deviceInfo, SPDRP_CLASS);

        devices.append({
            QString::fromWCharArray(instanceId),
            displayName,
            setupClass
        });
    }

    const DWORD lastError = GetLastError();
    SetupDiDestroyDeviceInfoList(deviceInfoSet);

    if (lastError != ERROR_NO_MORE_ITEMS && errorMessage) {
        *errorMessage = QStringLiteral("SetupDiEnumDeviceInfo failed: %1")
                            .arg(lastError);
    }

    return devices;
}

QList<SerialPortInfo> WindowsDeviceBackend::scanSerialPorts(
    QString *errorMessage)
{
    // COM ports appear in the USB device list as "Name (COM7)".
    static const QRegularExpression portExpression(
        QStringLiteral(R"(\bCOM(\d+)\b)"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression trailingPortExpression(
        QStringLiteral(R"(\s*\(\s*COM\d+\s*\)\s*$)"),
        QRegularExpression::CaseInsensitiveOption);

    QList<SerialPortInfo> ports;
    QSet<QString> seenPorts;
    const QList<UsbDeviceInfo> devices = scan(errorMessage);
    for (const UsbDeviceInfo &device : devices) {
        const QRegularExpressionMatch match =
            portExpression.match(device.displayName);
        if (!match.hasMatch())
            continue;

        const QString number = match.captured(1);
        const QString name = QStringLiteral("COM%1").arg(number);
        QString description = device.displayName;
        description.remove(trailingPortExpression);
        description = description.trimmed();
        if (description.compare(name, Qt::CaseInsensitive) == 0)
            description.clear();
        const QString key = name.toUpper();
        if (seenPorts.contains(key))
            continue;
        seenPorts.insert(key);
        ports.append({name, number, description});
    }
    return ports;
}
