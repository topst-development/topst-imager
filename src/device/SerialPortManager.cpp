// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "SerialPortManager.h"

#include "IDeviceBackend.h"

#include <QCollator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QVariantMap>

#include <algorithm>

#ifdef Q_OS_LINUX
#include <sys/stat.h>
#include <unistd.h>
#endif

SerialPortManager::SerialPortManager(QObject *parent)
    : QObject(parent)
    , m_backend(createDeviceBackend())
{
    m_refreshTimer.setInterval(1000);
    connect(&m_refreshTimer, &QTimer::timeout,
            this, &SerialPortManager::refresh);
    m_accessProcess.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_accessProcess, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
        const QString output = QString::fromUtf8(
            m_accessProcess.readAll()).trimmed();
        const bool success = exitStatus == QProcess::NormalExit
            && exitCode == 0;
        finishAccessOperation(
            success,
            output.isEmpty()
                ? (success
                       ? QString()
                       : QStringLiteral("The device access command failed with exit code %1.")
                             .arg(exitCode))
                : output);
    });
    connect(&m_accessProcess, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart
            || m_accessOperation == AccessOperation::None) {
            return;
        }
        finishAccessOperation(false, m_accessProcess.errorString());
    });
    refresh();
    m_refreshTimer.start();
}

SerialPortManager::~SerialPortManager() = default;

QVariantList SerialPortManager::ports() const { return m_ports; }
int SerialPortManager::selectedPortPosition() const
{
    return m_selectedPortPosition;
}
QString SerialPortManager::selectedPortName() const
{
    return m_selectedPortName;
}
QString SerialPortManager::selectedPortNumber() const
{
    return m_selectedPortNumber;
}
bool SerialPortManager::selectedPortAccessible() const
{
    return m_selectedPortAccessible;
}
bool SerialPortManager::permissionSetupSupported() const
{
#ifdef Q_OS_LINUX
    return true;
#else
    return false;
#endif
}
bool SerialPortManager::permissionOperationBusy() const
{
    return m_permissionOperationBusy;
}
bool SerialPortManager::temporaryAccessActive() const
{
    return m_temporaryAccessActive;
}
QString SerialPortManager::errorString() const { return m_errorString; }

void SerialPortManager::refresh()
{
    QString scanError;
    QList<SerialPortInfo> scanned = m_backend->scanSerialPorts(&scanError);

    // Natural order keeps COM3 before COM10 and ttyUSB2 before ttyUSB10.
    QCollator collator;
    collator.setNumericMode(true);
    std::sort(scanned.begin(), scanned.end(),
              [&collator](const SerialPortInfo &left,
                          const SerialPortInfo &right) {
                  return collator.compare(left.name, right.name) < 0;
              });

    QVariantList nextPorts;
    QSet<QString> seenPorts;
    for (const SerialPortInfo &info : scanned) {
        const QString key = info.name.toUpper();
        if (seenPorts.contains(key))
            continue;
        seenPorts.insert(key);

        QVariantMap port;
        port.insert(QStringLiteral("name"), info.name);
        // "number" stays the QML-facing key; it holds the FWDN port token.
        port.insert(QStringLiteral("number"), info.token);
        port.insert(QStringLiteral("description"), info.description);
        port.insert(QStringLiteral("label"), info.description.isEmpty()
                        ? info.name
                        : QStringLiteral("%1 - %2").arg(info.name,
                                                         info.description));
        nextPorts.append(port);
    }

    int nextPosition = -1;
    for (int i = 0; i < nextPorts.size(); ++i) {
        if (nextPorts.at(i).toMap().value(QStringLiteral("name")).toString()
            == m_selectedPortName) {
            nextPosition = i;
            break;
        }
    }
    if (nextPosition < 0 && nextPorts.size() == 1)
        nextPosition = 0;

    const QString nextName = nextPosition >= 0
        ? nextPorts.at(nextPosition).toMap()
              .value(QStringLiteral("name")).toString()
        : QString();
    const QString nextNumber = nextPosition >= 0
        ? nextPorts.at(nextPosition).toMap()
              .value(QStringLiteral("number")).toString()
        : QString();
    const bool listChanged = nextPorts != m_ports;
    const bool selectionChanged = nextPosition != m_selectedPortPosition
        || nextName != m_selectedPortName
        || nextNumber != m_selectedPortNumber;

    m_ports = nextPorts;
    m_selectedPortPosition = nextPosition;
    m_selectedPortName = nextName;
    m_selectedPortNumber = nextNumber;
    if (listChanged)
        emit portsChanged();
    if (selectionChanged)
        emit selectedPortChanged();
    updateSelectedPortAccess();
    setErrorString(scanError);
}

void SerialPortManager::selectPortAt(int position)
{
    if (position < 0 || position >= m_ports.size())
        return;
    const QVariantMap port = m_ports.at(position).toMap();
    const QString name = port.value(QStringLiteral("name")).toString();
    const QString number = port.value(QStringLiteral("number")).toString();
    if (position == m_selectedPortPosition
        && name == m_selectedPortName
        && number == m_selectedPortNumber)
        return;

    m_selectedPortPosition = position;
    m_selectedPortName = name;
    m_selectedPortNumber = number;
    emit selectedPortChanged();
    updateSelectedPortAccess();
}

void SerialPortManager::grantSelectedPortAccess()
{
#ifdef Q_OS_LINUX
    if (m_permissionOperationBusy)
        return;
    if (m_selectedPortNumber.isEmpty()) {
        emit accessOperationFinished(
            QStringLiteral("grant"), false,
            QStringLiteral("Select a serial device first."));
        return;
    }
    updateSelectedPortAccess();
    if (m_selectedPortAccessible) {
        emit accessOperationFinished(QStringLiteral("grant"), true,
                                     QString());
        return;
    }
    if (!selectedPortIsValidDevice()) {
        emit accessOperationFinished(
            QStringLiteral("grant"), false,
            QStringLiteral("The selected serial device is not a valid ttyUSB or ttyACM character device."));
        return;
    }
    startAccessOperation(AccessOperation::Grant);
#else
    emit accessOperationFinished(
        QStringLiteral("grant"), false,
        QStringLiteral("Temporary serial access is available only on Linux."));
#endif
}

void SerialPortManager::releaseTemporaryAccess()
{
#ifdef Q_OS_LINUX
    if (m_permissionOperationBusy) {
        if (m_accessOperation == AccessOperation::Grant)
            m_releaseRequested = true;
        return;
    }
    if (!m_temporaryAccessActive)
        return;
    if (!QFileInfo::exists(m_grantedPortNumber)) {
        clearTemporaryAccess();
        updateSelectedPortAccess();
        emit accessOperationFinished(QStringLiteral("release"), true,
                                     QString());
        return;
    }
    startAccessOperation(AccessOperation::Release);
#endif
}

QString SerialPortManager::trustedSystemExecutable(const QString &name) const
{
#ifdef Q_OS_LINUX
    const QString path = QStandardPaths::findExecutable(name);
    const QFileInfo info(path);
    const QString canonicalPath = info.canonicalFilePath();
    const QFileDevice::Permissions unsafe =
        QFileDevice::WriteGroup | QFileDevice::WriteOther;
    if (canonicalPath.isEmpty() || !info.isFile() || !info.isExecutable()
        || info.ownerId() != 0 || (info.permissions() & unsafe)
        || (!canonicalPath.startsWith(QStringLiteral("/usr/"))
            && !canonicalPath.startsWith(QStringLiteral("/bin/")))) {
        return QString();
    }
    return canonicalPath;
#else
    Q_UNUSED(name)
    return QString();
#endif
}

bool SerialPortManager::selectedPortIsValidDevice() const
{
#ifdef Q_OS_LINUX
    static const QRegularExpression allowedPath(
        QStringLiteral("^/dev/tty(?:USB|ACM)[0-9]+$"));
    if (!allowedPath.match(m_selectedPortNumber).hasMatch())
        return false;
    struct stat deviceInfo {};
    const QByteArray encodedPath = QFile::encodeName(m_selectedPortNumber);
    return ::stat(encodedPath.constData(), &deviceInfo) == 0
        && S_ISCHR(deviceInfo.st_mode);
#else
    return false;
#endif
}

void SerialPortManager::startAccessOperation(AccessOperation operation)
{
#ifdef Q_OS_LINUX
    const QString pkexec = trustedSystemExecutable(QStringLiteral("pkexec"));
    const QString setfacl =
        trustedSystemExecutable(QStringLiteral("setfacl"));
    if (pkexec.isEmpty()) {
        emit accessOperationFinished(
            operation == AccessOperation::Grant ? QStringLiteral("grant")
                                                : QStringLiteral("release"),
            false,
            QStringLiteral("pkexec was not found. Install policykit-1 and try again."));
        return;
    }
    if (setfacl.isEmpty()) {
        emit accessOperationFinished(
            operation == AccessOperation::Grant ? QStringLiteral("grant")
                                                : QStringLiteral("release"),
            false,
            QStringLiteral("setfacl was not found. Install the acl package and try again."));
        return;
    }

    QString port;
    QString userId;
    QStringList setfaclArguments;
    if (operation == AccessOperation::Grant) {
        port = m_selectedPortNumber;
        userId = QString::number(::geteuid());
        setfaclArguments = {
            QStringLiteral("-m"),
            QStringLiteral("u:%1:rw").arg(userId),
            port
        };
    } else {
        port = m_grantedPortNumber;
        userId = m_grantedUserId;
        setfaclArguments = {
            QStringLiteral("-x"),
            QStringLiteral("u:%1").arg(userId),
            port
        };
    }

    m_accessOperation = operation;
    if (operation == AccessOperation::Grant) {
        m_grantedPortNumber = port;
        m_grantedUserId = userId;
    }
    m_accessProcess.setProgram(pkexec);
    m_accessProcess.setArguments(QStringList{setfacl} + setfaclArguments);
    setPermissionOperationBusy(true);
    m_accessProcess.start();
#else
    Q_UNUSED(operation)
#endif
}

void SerialPortManager::finishAccessOperation(bool success,
                                              const QString &details)
{
    const AccessOperation completedOperation = m_accessOperation;
    m_accessOperation = AccessOperation::None;
    setPermissionOperationBusy(false);

    if (completedOperation == AccessOperation::Grant) {
        if (success) {
            m_temporaryAccessActive = true;
            emit temporaryAccessChanged();
        } else {
            m_grantedPortNumber.clear();
            m_grantedUserId.clear();
        }
        updateSelectedPortAccess();
        const bool verified = success && m_selectedPortAccessible;
        const bool releaseAfterGrant = m_releaseRequested || !verified;
        m_releaseRequested = false;
        emit accessOperationFinished(
            QStringLiteral("grant"), verified,
            verified
                ? QString()
                : (details.isEmpty()
                       ? QStringLiteral("The serial device is still not accessible after setfacl completed.")
                       : details));
        if (releaseAfterGrant && m_temporaryAccessActive) {
            QTimer::singleShot(
                0, this, &SerialPortManager::releaseTemporaryAccess);
        }
        return;
    }

    if (completedOperation == AccessOperation::Release) {
        m_releaseRequested = false;
        if (success)
            clearTemporaryAccess();
        updateSelectedPortAccess();
        emit accessOperationFinished(QStringLiteral("release"), success,
                                     details);
    }
}

void SerialPortManager::updateSelectedPortAccess()
{
    bool accessible = !m_selectedPortNumber.isEmpty();
#ifdef Q_OS_LINUX
    if (accessible) {
        const QByteArray encodedPath = QFile::encodeName(m_selectedPortNumber);
        accessible = ::access(encodedPath.constData(), R_OK | W_OK) == 0;
    }
#endif
    if (m_selectedPortAccessible == accessible)
        return;
    m_selectedPortAccessible = accessible;
    emit selectedPortAccessChanged();
}

void SerialPortManager::setPermissionOperationBusy(bool busy)
{
    if (m_permissionOperationBusy == busy)
        return;
    m_permissionOperationBusy = busy;
    emit permissionOperationBusyChanged();
}

void SerialPortManager::clearTemporaryAccess()
{
    if (!m_temporaryAccessActive && m_grantedPortNumber.isEmpty())
        return;
    m_temporaryAccessActive = false;
    m_grantedPortNumber.clear();
    m_grantedUserId.clear();
    emit temporaryAccessChanged();
}

void SerialPortManager::setErrorString(const QString &message)
{
    if (m_errorString == message)
        return;
    m_errorString = message;
    emit errorStringChanged();
}
