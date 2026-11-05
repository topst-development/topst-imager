// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QString>
#include <QUrl>

namespace TrustedUrlPolicy {

QString officialDownloadHost();
bool isOfficialHttpsUrl(const QUrl &url);
bool isAllowedPackageUrl(const QUrl &url);
bool isAllowedCatalogUrl(const QUrl &url);

} // namespace TrustedUrlPolicy
