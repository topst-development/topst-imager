#include "IDeviceBackend.h"

#ifdef Q_OS_WIN
#include "WindowsDeviceBackend.h"
#else
#include "LinuxDeviceBackend.h"
#endif

std::unique_ptr<IDeviceBackend> createDeviceBackend()
{
#ifdef Q_OS_WIN
    return std::make_unique<WindowsDeviceBackend>();
#else
    return std::make_unique<LinuxDeviceBackend>();
#endif
}

QString devicePlatformKey()
{
#ifdef Q_OS_WIN
    return QStringLiteral("windows");
#else
    return QStringLiteral("linux");
#endif
}
