// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef FWDNMANAGER_H
#define FWDNMANAGER_H

#include <QObject>
#include <QProcess>
#include <QQueue>
#include <QStringList>

#include "fwdn/FwdnOutputParser.h"

class FwdnManager : public QObject
{
    Q_OBJECT
    // QML에서 바인딩할 프로퍼티 정의
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit FwdnManager(QObject *parent = nullptr);

    // QML에서 버튼 클릭 시 호출할 함수
    Q_INVOKABLE void startFlashing(const QString &deviceId,
                                     const QString &workDirectory,
                                     const QString &imageFileName,
                                     const QString &portNumber);
    Q_INVOKABLE void cancelFlashing();
    Q_INVOKABLE void resetState();

    int progress() const;
    QString statusMessage() const;
    bool busy() const;
    QString fwdnExecutable() const;

signals:
    void progressChanged();
    void statusMessageChanged();
    void busyChanged();
    void flashingFinished(bool success, const QString &message);
    void flashingCanceled();
    void aiBootModeRequired();
    void aiConnectionRequired();
    void aiNetworkRequired();
    void aiUsbConnectionRequired();
    void d3ConnectionRequired();
    void d3BootModeRequired();
    void vcpConnectionRequired();
    void vcpFwdnFailed();
    void vcpUsbConnectionRequired();

private slots:
    void onProcessStarted();
    void onProcessReadyRead();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessError(QProcess::ProcessError error);

private:
    bool enqueueCommandsForDevice(const QString &deviceId,
                                  const QString &imageFileName,
                                  QString *errorMessage);
    bool enqueueD3GCommands(const QString &imageFileName,
                            QString *errorMessage);
    bool enqueueAIGCommands(const QString &imageFileName,
                            QString *errorMessage);
    bool enqueueVCPGCommands(const QString &imageFileName,
                             QString *errorMessage);
    void createProcess();
    void consumeProcessOutput(QProcess *process);
    void processCapturedOutput(QString text);
    void runNextCommand();
    void rememberProcessOutput(const QString &text);
    QString recentProcessError() const;
    QString processErrorDescription(QProcess::ProcessError error) const;
    void setStatus(const QString &message, int progressValue);
    void setBusy(bool busy);

    QProcess *m_process;
    QQueue<QStringList> m_commandQueue;

    QString m_workDirectory;
    QString m_supportDirectory;
    QString m_imageFilePath;
    QString m_fwdnExecutable;
    QString m_processProgram;
    QStringList m_processArgumentPrefix;
    bool m_usesConsoleCapture = false;
    QString m_aiPortNumber;
    QString m_vcpPortNumber;
    QString m_recentProcessOutput;
    FwdnOutputParser m_outputParser;
    int m_progress;
    QString m_statusMessage;
    int m_totalSteps;
    int m_currentStep;
    bool m_currentCommandWritesImage = false;
    bool m_currentDeviceIsAiG = false;
    bool m_currentDeviceIsD3G = false;
    bool m_currentDeviceIsVcpG = false;
    bool m_vcpPortNumberSent = false;
    bool m_busy = false;
    bool m_cancelRequested = false;
    bool m_terminalErrorReported = false;
};

#endif // FWDNMANAGER_H
