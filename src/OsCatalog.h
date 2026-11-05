// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QFileSystemWatcher>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QVariantList>

class QNetworkReply;

class OsCatalog : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString sourceUrl READ sourceUrl NOTIFY sourceUrlChanged)

public:
    explicit OsCatalog(const QString &catalogPath = QString(),
                       QObject *parent = nullptr);

    QVariantList devices() const;
    QString errorString() const;
    bool loading() const;
    QString sourceUrl() const;

    Q_INVOKABLE bool reload();
    Q_INVOKABLE void refreshFromServer(const QString &url);
    Q_INVOKABLE QString formatBytes(qint64 bytes) const;

signals:
    void devicesChanged();
    void errorStringChanged();
    void loadingChanged();
    void sourceUrlChanged();

private:
    bool applyCatalogData(const QByteArray &data,
                          const QString &sourceDescription,
                          bool requireTrustedPackages = false);
    void cacheCatalogData(const QByteArray &data);
    void scheduleReload();
    void setErrorString(const QString &message);
    void setLoading(bool loading);
    void setSourceUrl(const QString &url);

    QString m_catalogPath;
    QVariantList m_devices;
    QString m_errorString;
    bool m_loading = false;
    QString m_sourceUrl;
    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;
    QNetworkAccessManager m_networkManager;
    QPointer<QNetworkReply> m_reply;
};
