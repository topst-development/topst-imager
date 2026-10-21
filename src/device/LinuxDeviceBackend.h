#pragma once

#include "IDeviceBackend.h"

// Enumerates USB devices and USB serial ports through sysfs, so it needs no
// libudev or libusb at build time.
class LinuxDeviceBackend final : public IDeviceBackend
{
public:
    QList<UsbDeviceInfo> scan(QString *errorMessage) override;
    QList<SerialPortInfo> scanSerialPorts(QString *errorMessage) override;
};
