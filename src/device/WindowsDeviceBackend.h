#pragma once

#include "IDeviceBackend.h"

class WindowsDeviceBackend final : public IDeviceBackend
{
public:
    QList<UsbDeviceInfo> scan(QString *errorMessage) override;
    QList<SerialPortInfo> scanSerialPorts(QString *errorMessage) override;
};
