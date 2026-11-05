// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "TrustedUrlPolicy.h"

namespace {
constexpr auto OfficialDownloadHost =
    "topst-downloads.s3.ap-northeast-2.amazonaws.com";

bool hasSafeAuthority(const QUrl &url)
{
    const int port = url.port(-1);
    return url.isValid()
        && url.scheme().compare(QStringLiteral("https"),
                                Qt::CaseInsensitive) == 0
        && url.host().compare(
               QString::fromLatin1(OfficialDownloadHost),
               Qt::CaseInsensitive) == 0
        && url.userInfo().isEmpty()
        && (port == -1 || port == 443);
}
}

namespace TrustedUrlPolicy {

QString officialDownloadHost()
{
    return QString::fromLatin1(OfficialDownloadHost);
}

bool isOfficialHttpsUrl(const QUrl &url)
{
    return hasSafeAuthority(url);
}

bool isAllowedPackageUrl(const QUrl &url)
{
    return hasSafeAuthority(url)
        && url.path().endsWith(QStringLiteral(".zip"),
                               Qt::CaseInsensitive);
}

bool isAllowedCatalogUrl(const QUrl &url)
{
    return hasSafeAuthority(url)
        && url.path().endsWith(QStringLiteral(".json"),
                               Qt::CaseInsensitive);
}

} // namespace TrustedUrlPolicy
