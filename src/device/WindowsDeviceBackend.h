// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include "IDeviceBackend.h"

class WindowsDeviceBackend final : public IDeviceBackend
{
public:
    QList<UsbDeviceInfo> scan(QString *errorMessage) override;
    QList<SerialPortInfo> scanSerialPorts(QString *errorMessage) override;
};
