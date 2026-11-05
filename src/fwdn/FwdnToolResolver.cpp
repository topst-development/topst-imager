// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "FwdnToolResolver.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

namespace {

// Bundled FWDN executables carry a ".exe" suffix on Windows only.
QString platformExecutableName(const QString &baseName)
{
#ifdef Q_OS_WIN
    return baseName + QStringLiteral(".exe");
#else
    return baseName;
#endif
}

// VtcUsbPort.dll is the Windows VTC USB transport. Other platforms talk to
// the board through the system USB stack and need no extra runtime file.
QStringList platformRuntimeFiles()
{
#ifdef Q_OS_WIN
    return {QStringLiteral("VtcUsbPort.dll")};
#else
    return {};
#endif
}

QString normalizedDeviceId(const QString &deviceId)
{
    QString normalized = deviceId.trimmed().toLower();
    if (normalized.startsWith(QStringLiteral("topst ")))
        normalized.remove(0, 6);
    return normalized;
}

bool containsAllSupportFiles(const FwdnToolDefinition &definition,
                             const QString &directory)
{
    if (directory.isEmpty() || !QFileInfo(directory).isDir())
        return false;
    const QDir base(directory);
    for (const QString &relativePath : definition.supportFiles) {
        if (!QFileInfo(base.filePath(relativePath)).isFile())
            return false;
    }
    return true;
}

bool isInsideDirectory(const QString &rootPath, const QString &path)
{
    const QString root = QFileInfo(rootPath).canonicalFilePath();
    const QString target = QFileInfo(path).canonicalFilePath();
    if (root.isEmpty() || target.isEmpty())
        return false;

    const QString relative = QDir(root).relativeFilePath(target);
    return !QDir::isAbsolutePath(relative)
        && relative != QStringLiteral("..")
        && !relative.startsWith(QStringLiteral("../"))
        && !relative.startsWith(QStringLiteral("..\\"));
}

QString findSupportDirectoryInPackage(
    const FwdnToolDefinition &definition,
    const QString &packageRoot,
    const QString &imagePath)
{
    const QString canonicalRoot = QFileInfo(packageRoot).canonicalFilePath();
    QString candidate = QFileInfo(imagePath).canonicalPath();
    while (!candidate.isEmpty() && isInsideDirectory(canonicalRoot, candidate)) {
        if (containsAllSupportFiles(definition, candidate))
            return candidate;
        if (QDir::cleanPath(candidate).compare(
                QDir::cleanPath(canonicalRoot), Qt::CaseInsensitive) == 0) {
            break;
        }
        QDir parent(candidate);
        if (!parent.cdUp())
            break;
        candidate = parent.absolutePath();
    }

    if (definition.supportFiles.isEmpty())
        return canonicalRoot;

    const QString marker = definition.supportFiles.constFirst();
    const QString markerName = QFileInfo(marker).fileName();
    QDirIterator iterator(canonicalRoot, {markerName}, QDir::Files,
                          QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QFileInfo markerInfo(iterator.next());
        QString possibleRoot = markerInfo.absolutePath();
        const QString markerDirectory = QFileInfo(marker).path();
        if (markerDirectory != QStringLiteral(".")) {
            const int levels = markerDirectory.count(QLatin1Char('/')) + 1;
            QDir parent(possibleRoot);
            for (int level = 0; level < levels && parent.cdUp(); ++level) {
            }
            possibleRoot = parent.absolutePath();
        }
        if (isInsideDirectory(canonicalRoot, possibleRoot)
            && containsAllSupportFiles(definition, possibleRoot)) {
            return possibleRoot;
        }
    }
    return {};
}

} // namespace

namespace FwdnToolResolver {

FwdnToolDefinition definitionForDevice(const QString &deviceId)
{
    const QString normalized = normalizedDeviceId(deviceId);
    if (normalized == QStringLiteral("d3-g")) {
        return {
            QStringLiteral("fwdn_d3"),
            platformExecutableName(QStringLiteral("fwdn_d3")),
            {QStringLiteral("boot-firmware/fwdn.json"),
             QStringLiteral("boot-firmware/boot.single.json")},
            platformRuntimeFiles()
        };
    }
    if (normalized == QStringLiteral("ai-g")) {
        return {
            QStringLiteral("fwdn_ai"),
            platformExecutableName(QStringLiteral("fwdn_ai")),
            {QStringLiteral("boot-firmware/tcc750x_fwdn.json"),
             QStringLiteral("boot-firmware/tcc750x_boot.json")},
            {}
        };
    }
    if (normalized == QStringLiteral("vcp-g")) {
        return {
            QStringLiteral("fwdn_vcp"),
            platformExecutableName(QStringLiteral("fwdn_vcp")),
            {QStringLiteral("vcp_fwdn.rom")},
            platformRuntimeFiles()
        };
    }
    return {};
}

QString bundledToolDirectory(const QString &deviceId,
                             const QString &applicationDirectory)
{
    const FwdnToolDefinition definition = definitionForDevice(deviceId);
    if (!definition.isValid())
        return {};
    return QDir(applicationDirectory)
        .filePath(QStringLiteral("tools/%1").arg(definition.folderName));
}

QString bundledExecutable(const QString &deviceId,
                          const QString &applicationDirectory)
{
    const FwdnToolDefinition definition = definitionForDevice(deviceId);
    const QString directory = bundledToolDirectory(deviceId,
                                                    applicationDirectory);
    return definition.isValid() && !directory.isEmpty()
        ? QDir(directory).filePath(definition.executableName)
        : QString();
}

QString resolveSupportDirectory(const FwdnToolDefinition &definition,
                                const QString &workDirectory,
                                const QString &imagePath)
{
    if (!definition.isValid() || !QFileInfo(workDirectory).isDir())
        return {};

    if (isInsideDirectory(workDirectory, imagePath)) {
        return findSupportDirectoryInPackage(definition, workDirectory,
                                             imagePath);
    }

    return containsAllSupportFiles(definition, workDirectory)
        ? QFileInfo(workDirectory).canonicalFilePath()
        : QString();
}

QStringList missingSupportFiles(const FwdnToolDefinition &definition,
                                const QString &supportDirectory)
{
    QStringList missing;
    const QDir directory(supportDirectory);
    for (const QString &relativePath : definition.supportFiles) {
        if (!QFileInfo(directory.filePath(relativePath)).isFile())
            missing.append(relativePath);
    }
    return missing;
}

} // namespace FwdnToolResolver
