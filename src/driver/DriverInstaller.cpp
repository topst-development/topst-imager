// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "DriverInstaller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#ifdef Q_OS_WIN
#include <QGuiApplication>
#include <QWindow>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace {

constexpr auto VtcInstallerFileName =
    "VTC Driver Installer v5.0.0.14 for win10 x64.exe";

} // namespace

DriverInstaller::DriverInstaller(QObject *parent)
    : QObject(parent)
    , m_installerPath(
          QDir(QCoreApplication::applicationDirPath())
              .filePath(QStringLiteral("drivers/vtc/")
                        + QString::fromLatin1(VtcInstallerFileName)))
{
#ifdef Q_OS_WIN
    m_completionTimer.setInterval(250);
    connect(&m_completionTimer, &QTimer::timeout, this, [this]() {
        const DWORD waitResult = WaitForSingleObject(m_installerHandle, 0);
        if (waitResult == WAIT_TIMEOUT)
            return;

        DWORD exitCode = ERROR_GEN_FAILURE;
        const bool completed = waitResult == WAIT_OBJECT_0
            && GetExitCodeProcess(m_installerHandle, &exitCode);
        m_completionTimer.stop();
        CloseHandle(m_installerHandle);
        m_installerHandle = nullptr;
        finishInstallation(completed && exitCode == 0, int(exitCode));
    });
#else
    // The VTC driver is a Windows-only package. Linux reaches the board
    // through the kernel USB stack and needs a udev rule instead.
    m_statusMessage = QStringLiteral(
        "Linux needs no VTC driver. Allow USB access with a udev rule "
        "(see README).");
#endif
}

DriverInstaller::~DriverInstaller()
{
#ifdef Q_OS_WIN
    // Closing our tracking handle does not terminate an active installer.
    if (m_installerHandle)
        CloseHandle(m_installerHandle);
#endif
}

void DriverInstaller::finishInstallation(bool success, int exitCode)
{
    setBusy(false);
    const QString message = success
        ? QStringLiteral("VTC 드라이버 설치가 완료되었습니다.")
        : QStringLiteral("VTC 드라이버 설치 프로그램이 종료되었습니다. 종료 코드: %1")
              .arg(exitCode);
    setStatusMessage(message);
    if (!success)
        setErrorString(message);
    emit installationFinished(success, message);
}

bool DriverInstaller::available() const
{
#ifdef Q_OS_WIN
    return QFileInfo::exists(m_installerPath);
#else
    return false;
#endif
}

bool DriverInstaller::busy() const
{
    return m_busy;
}

QString DriverInstaller::statusMessage() const
{
    return m_statusMessage;
}

QString DriverInstaller::errorString() const
{
    return m_errorString;
}

void DriverInstaller::installVtcDriver()
{
    if (m_busy)
        return;

#ifndef Q_OS_WIN
    emit installationFinished(false, m_statusMessage);
    return;
#else
    if (!available()) {
        const QString message = QStringLiteral(
            "VTC 드라이버 설치 파일을 찾을 수 없습니다: %1")
                                    .arg(QDir::toNativeSeparators(
                                        m_installerPath));
        setErrorString(message);
        setStatusMessage(message);
        emit installationFinished(false, message);
        return;
    }

    setErrorString(QString());
    setStatusMessage(QStringLiteral(
        "VTC 드라이버 설치 프로그램을 시작하는 중입니다..."));
    setBusy(true);
#ifdef Q_OS_WIN
    const std::wstring installerPath = QDir::toNativeSeparators(m_installerPath)
                                          .toStdWString();
    const std::wstring workingDirectory = QDir::toNativeSeparators(
        QFileInfo(m_installerPath).absolutePath()).toStdWString();
    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    if (QWindow *window = QGuiApplication::focusWindow())
        info.hwnd = reinterpret_cast<HWND>(window->winId());
    info.lpVerb = L"runas";
    info.lpFile = installerPath.c_str();
    info.lpDirectory = workingDirectory.c_str();
    info.nShow = SW_SHOWNORMAL;

    if (!ShellExecuteExW(&info)) {
        const DWORD error = GetLastError();
        setBusy(false);
        const QString message = error == ERROR_CANCELLED
            ? QStringLiteral("드라이버 설치 관리자 권한 요청을 취소했습니다.")
            : QStringLiteral("VTC 드라이버 설치 프로그램을 실행할 수 없습니다. Windows 오류: %1")
                  .arg(error);
        setErrorString(message);
        setStatusMessage(message);
        emit installationFinished(false, message);
        return;
    }
    if (!info.hProcess) {
        setBusy(false);
        const QString message = QStringLiteral("드라이버 설치 프로그램의 실행 상태를 확인할 수 없습니다.");
        setErrorString(message);
        setStatusMessage(message);
        emit installationFinished(false, message);
        return;
    }
    m_installerHandle = info.hProcess;
    setStatusMessage(QStringLiteral("VTC 드라이버 설치 프로그램이 실행되었습니다."));
    m_completionTimer.start();
#endif
#endif
}

void DriverInstaller::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void DriverInstaller::setStatusMessage(const QString &message)
{
    if (m_statusMessage == message)
        return;
    m_statusMessage = message;
    emit statusMessageChanged();
}

void DriverInstaller::setErrorString(const QString &message)
{
    if (m_errorString == message)
        return;
    m_errorString = message;
    emit errorStringChanged();
}
