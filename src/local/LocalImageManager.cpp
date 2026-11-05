// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "LocalImageManager.h"
#include "../fwdn/FwdnToolResolver.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStringList>

LocalImageManager::LocalImageManager(QObject *parent)
    : QObject(parent)
{
}

QVariantMap LocalImageManager::inspectImage(const QString &deviceId,
                                             const QUrl &fileUrl) const
{
    QVariantMap result;
    result.insert(QStringLiteral("valid"), false);

    const QString normalizedId = deviceId.trimmed().toLower();
    const bool isVcp = normalizedId == QStringLiteral("vcp-g")
        || normalizedId == QStringLiteral("topst vcp-g");
    const QString expectedSuffix = isVcp
        ? QStringLiteral("rom") : QStringLiteral("fai");

    const QString localPath = fileUrl.isLocalFile()
        ? fileUrl.toLocalFile()
        : fileUrl.toString();
    const QFileInfo imageInfo(localPath);
    if (!imageInfo.exists() || !imageInfo.isFile()) {
        result.insert(QStringLiteral("error"),
                      QStringLiteral("선택한 이미지 파일이 존재하지 않습니다."));
        return result;
    }

    if (imageInfo.suffix().compare(expectedSuffix,
                                   Qt::CaseInsensitive) != 0) {
        result.insert(
            QStringLiteral("error"),
            QStringLiteral(".%1 확장자 파일을 선택하세요.")
                .arg(expectedSuffix));
        return result;
    }

    if (isVcp
        && imageInfo.fileName().compare(QStringLiteral("vcp_fwdn.rom"),
                                        Qt::CaseInsensitive) == 0) {
        result.insert(
            QStringLiteral("error"),
            QStringLiteral(
                "vcp_fwdn.rom이 아닌 플래싱할 VCP-G ROM 이미지를 선택하세요."));
        return result;
    }

    const FwdnToolDefinition toolDefinition =
        FwdnToolResolver::definitionForDevice(deviceId);
    if (!toolDefinition.isValid()) {
        result.insert(QStringLiteral("error"),
                      QStringLiteral("지원하지 않는 보드입니다: %1")
                          .arg(deviceId));
        return result;
    }

    const QDir toolDirectory(
        FwdnToolResolver::bundledToolDirectory(
            deviceId, QCoreApplication::applicationDirPath()));
    QStringList missingFiles;
    if (!QFileInfo::exists(
            toolDirectory.filePath(toolDefinition.executableName))) {
        missingFiles.append(toolDefinition.executableName);
    }
    const QStringList requiredFiles = toolDefinition.runtimeFiles
        + toolDefinition.supportFiles;
    for (const QString &relativePath : requiredFiles) {
        if (!QFileInfo::exists(toolDirectory.filePath(relativePath)))
            missingFiles.append(relativePath);
    }

    if (!missingFiles.isEmpty()) {
        result.insert(
            QStringLiteral("error"),
            QStringLiteral(
                "선택한 보드의 FWDN 도구 파일이 부족합니다.\n경로: %1\n누락: %2")
                .arg(QDir::toNativeSeparators(toolDirectory.absolutePath()),
                     missingFiles.join(QStringLiteral(", "))));
        return result;
    }

    result.insert(QStringLiteral("valid"), true);
    result.insert(QStringLiteral("file_name"), imageInfo.fileName());
    result.insert(QStringLiteral("file_path"), imageInfo.absoluteFilePath());
    result.insert(QStringLiteral("file_size"), imageInfo.size());
    result.insert(QStringLiteral("work_directory"),
                  toolDirectory.absolutePath());
    result.insert(QStringLiteral("image_file"),
                  imageInfo.absoluteFilePath());
    result.insert(QStringLiteral("tool_directory"),
                  toolDirectory.absolutePath());
    return result;
}
