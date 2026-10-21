#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantMap>

class LocalImageManager : public QObject
{
    Q_OBJECT

public:
    explicit LocalImageManager(QObject *parent = nullptr);

    Q_INVOKABLE QVariantMap inspectImage(const QString &deviceId,
                                         const QUrl &fileUrl) const;
};