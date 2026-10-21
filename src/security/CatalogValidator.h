#pragma once

#include <QJsonArray>
#include <QString>

namespace CatalogValidator {

bool validateTrustedPackages(const QJsonArray &devices,
                             QString *errorMessage);

} // namespace CatalogValidator
