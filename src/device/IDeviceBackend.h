// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QList>
#include <QString>

#include <memory>

struct UsbDeviceInfo
{
    QString instanceId;
    QString displayName;
    QString setupClass;
};

struct SerialPortInfo
{
    // Name shown to the user: "COM7" on Windows, "ttyUSB0" on Linux.
    QString name;
    // Value handed to FWDN as the port: "7" on Windows, "/dev/ttyUSB0" on Linux.
    QString token;
    QString description;
};

class IDeviceBackend
{
public:
    virtual ~IDeviceBackend() = default;
    virtual QList<UsbDeviceInfo> scan(QString *errorMessage) = 0;
    virtual QList<SerialPortInfo> scanSerialPorts(QString *errorMessage) = 0;
};

// Returns the USB/serial backend for the platform this binary was built for.
std::unique_ptr<IDeviceBackend> createDeviceBackend();

// Key used for the "platforms" section of data/device-hardware.json.
QString devicePlatformKey();
