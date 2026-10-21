#pragma once

#include <QString>
#include <QUrl>

namespace TrustedUrlPolicy {

QString officialDownloadHost();
bool isOfficialHttpsUrl(const QUrl &url);
bool isAllowedPackageUrl(const QUrl &url);
bool isAllowedCatalogUrl(const QUrl &url);

} // namespace TrustedUrlPolicy
