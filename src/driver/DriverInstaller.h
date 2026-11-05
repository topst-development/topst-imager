// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>

class DriverInstaller : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage
               NOTIFY statusMessageChanged)
    Q_PROPERTY(QString errorString READ errorString
               NOTIFY errorStringChanged)

public:
    explicit DriverInstaller(QObject *parent = nullptr);
    ~DriverInstaller() override;

    bool available() const;
    bool busy() const;
    QString statusMessage() const;
    QString errorString() const;

    Q_INVOKABLE void installVtcDriver();

signals:
    void busyChanged();
    void statusMessageChanged();
    void errorStringChanged();
    void installationFinished(bool success, const QString &message);

private:
    void setBusy(bool busy);
    void setStatusMessage(const QString &message);
    void setErrorString(const QString &message);
    void finishInstallation(bool success, int exitCode);

#ifdef Q_OS_WIN
    QTimer m_completionTimer;
    void *m_installerHandle = nullptr;
#endif
    QString m_installerPath;
    bool m_busy = false;
    QString m_statusMessage;
    QString m_errorString;
};
