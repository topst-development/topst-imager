// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "LinuxDeviceBackend.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {

constexpr auto UsbDevicesPath = "/sys/bus/usb/devices";
constexpr auto TtyClassPath = "/sys/class/tty";

QString readAttribute(const QString &directory, const QString &name)
{
    QFile file(QDir(directory).filePath(name));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(file.readAll()).trimmed();
}

// A tty's "device" link points at the USB interface. The attributes that
// describe the product live on the parent USB device, a level or two up.
QString usbDeviceDirectoryForTty(const QString &ttyPath)
{
    QString directory = QFileInfo(QDir(ttyPath).filePath(
        QStringLiteral("device"))).canonicalFilePath();
    for (int level = 0; level < 3 && !directory.isEmpty(); ++level) {
        if (QFileInfo::exists(QDir(directory).filePath(
                QStringLiteral("idVendor")))) {
            return directory;
        }
        QDir parent(directory);
        if (!parent.cdUp())
            break;
        directory = parent.absolutePath();
    }
    return {};
}

QString joinNonEmpty(const QString &manufacturer, const QString &product)
{
    if (manufacturer.isEmpty())
        return product;
    if (product.isEmpty())
        return manufacturer;
    if (product.contains(manufacturer, Qt::CaseInsensitive))
        return product;
    return manufacturer + QLatin1Char(' ') + product;
}

} // namespace

QList<UsbDeviceInfo> LinuxDeviceBackend::scan(QString *errorMessage)
{
    QList<UsbDeviceInfo> devices;
    const QDir root(QString::fromLatin1(UsbDevicesPath));
    if (!root.exists()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "USB device information is unavailable: %1")
                                .arg(QString::fromLatin1(UsbDevicesPath));
        }
        return devices;
    }

    const QFileInfoList entries =
        root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        // Names such as "1-2:1.0" are interfaces, not devices.
        if (entry.fileName().contains(QLatin1Char(':')))
            continue;

        const QString path = entry.absoluteFilePath();
        const QString vendor = readAttribute(path, QStringLiteral("idVendor"));
        const QString product = readAttribute(path, QStringLiteral("idProduct"));
        if (vendor.isEmpty() || product.isEmpty())
            continue;

        // Mirror the Windows instance ID shape so one hardware_ids pattern
        // such as "VID_xxxx&PID_xxxx" works on both platforms.
        QString instanceId = QStringLiteral("USB\\VID_%1&PID_%2")
                                 .arg(vendor.toUpper(), product.toUpper());
        const QString serial = readAttribute(path, QStringLiteral("serial"));
        instanceId += QLatin1Char('\\')
            + (serial.isEmpty() ? entry.fileName() : serial);

        devices.append({
            instanceId,
            joinNonEmpty(readAttribute(path, QStringLiteral("manufacturer")),
                         readAttribute(path, QStringLiteral("product"))),
            QStringLiteral("USB")
        });
    }
    return devices;
}

QList<SerialPortInfo> LinuxDeviceBackend::scanSerialPorts(QString *errorMessage)
{
    QList<SerialPortInfo> ports;
    const QDir root(QString::fromLatin1(TtyClassPath));
    if (!root.exists()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "Serial port information is unavailable: %1")
                                .arg(QString::fromLatin1(TtyClassPath));
        }
        return ports;
    }

    // FWDN boards enumerate as USB-to-UART bridges (ttyUSB*) or CDC-ACM
    // devices (ttyACM*). Built-in ttyS* ports are not board connections.
    const QStringList filters = {QStringLiteral("ttyUSB*"),
                                 QStringLiteral("ttyACM*")};
    const QFileInfoList entries = root.entryInfoList(
        filters, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        const QString deviceNode = QStringLiteral("/dev/") + entry.fileName();
        if (!QFileInfo::exists(deviceNode))
            continue;

        const QString usbDirectory =
            usbDeviceDirectoryForTty(entry.absoluteFilePath());
        QString description;
        if (!usbDirectory.isEmpty()) {
            description = joinNonEmpty(
                readAttribute(usbDirectory, QStringLiteral("manufacturer")),
                readAttribute(usbDirectory, QStringLiteral("product")));
        }
        ports.append({entry.fileName(), deviceNode, description});
    }
    return ports;
}
