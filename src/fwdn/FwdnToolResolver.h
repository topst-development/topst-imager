// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QString>
#include <QStringList>

struct FwdnToolDefinition
{
    QString folderName;
    QString executableName;
    QStringList supportFiles;
    QStringList runtimeFiles;

    bool isValid() const
    {
        return !folderName.isEmpty() && !executableName.isEmpty();
    }
};

namespace FwdnToolResolver {

FwdnToolDefinition definitionForDevice(const QString &deviceId);
QString bundledToolDirectory(const QString &deviceId,
                             const QString &applicationDirectory);
QString bundledExecutable(const QString &deviceId,
                          const QString &applicationDirectory);

// Official package images live below workDirectory. Their support files are
// resolved from the extracted package. A custom image lives outside the
// bundled tool workDirectory, so only that tool directory is used.
QString resolveSupportDirectory(const FwdnToolDefinition &definition,
                                const QString &workDirectory,
                                const QString &imagePath);
QStringList missingSupportFiles(const FwdnToolDefinition &definition,
                                const QString &supportDirectory);

} // namespace FwdnToolResolver
