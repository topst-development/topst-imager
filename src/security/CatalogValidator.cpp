// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "CatalogValidator.h"

#include "TrustedUrlPolicy.h"

#include <QJsonObject>
#include <QUrl>

namespace CatalogValidator {

bool validateTrustedPackages(const QJsonArray &devices,
                             QString *errorMessage)
{
    for (const QJsonValue &deviceValue : devices) {
        const QJsonArray categories = deviceValue.toObject()
            .value(QStringLiteral("categories")).toArray();
        for (const QJsonValue &categoryValue : categories) {
            const QJsonArray osList = categoryValue.toObject()
                .value(QStringLiteral("os_list")).toArray();
            for (const QJsonValue &osValue : osList) {
                const QJsonObject os = osValue.toObject();
                const QString downloadUrl = os
                    .value(QStringLiteral("download_url")).toString()
                    .trimmed();
                if (downloadUrl.isEmpty())
                    continue;

                const QString osId = os
                    .value(QStringLiteral("os_id")).toString();
                if (!TrustedUrlPolicy::isAllowedPackageUrl(
                        QUrl(downloadUrl))) {
                    if (errorMessage) {
                        *errorMessage = QStringLiteral(
                            "OS catalog package URL is not trusted: %1")
                                            .arg(osId);
                    }
                    return false;
                }

            }
        }
    }
    return true;
}

} // namespace CatalogValidator
