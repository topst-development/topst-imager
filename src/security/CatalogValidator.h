// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QJsonArray>
#include <QString>

namespace CatalogValidator {

bool validateTrustedPackages(const QJsonArray &devices,
                             QString *errorMessage);

} // namespace CatalogValidator
