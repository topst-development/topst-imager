// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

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
