// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "FwdnManager.h"
#include "fwdn/FwdnToolResolver.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

namespace {

// Windows hands FWDN the COM number ("7"); Linux hands it the device node
// ("/dev/ttyUSB0"). Anything else is rejected before it reaches a command line.
bool isValidFwdnPort(const QString &port)
{
#ifdef Q_OS_WIN
    static const QRegularExpression expression(
        QStringLiteral(R"(^[1-9]\d*$)"));
#else
    static const QRegularExpression expression(
        QStringLiteral(R"(^/dev/tty[A-Za-z0-9_.-]+$)"));
#endif
    return expression.match(port).hasMatch();
}

QString portDisplayName(const QString &port)
{
#ifdef Q_OS_WIN
    return QStringLiteral("COM%1").arg(port);
#else
    return port;
#endif
}

} // namespace

FwdnManager::FwdnManager(QObject *parent)
    : QObject(parent), m_process(nullptr), m_progress(0), m_totalSteps(0),
      m_currentStep(0)
{
    createProcess();
}

void FwdnManager::createProcess()
{
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_process, &QProcess::started,
            this, &FwdnManager::onProcessStarted);
    // QProcess 시그널 연결
    connect(m_process, &QProcess::readyReadStandardOutput,
            this, &FwdnManager::onProcessReadyRead);
    connect(m_process, &QProcess::readyReadStandardError,
            this, &FwdnManager::onProcessReadyRead);
    connect(m_process, &QProcess::finished,
            this, &FwdnManager::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred, this, &FwdnManager::onProcessError);
}

QString FwdnManager::fwdnExecutable() const
{
    return m_fwdnExecutable;
}

void FwdnManager::startFlashing(const QString &deviceId,
                                  const QString &workDirectory,
                                  const QString &imageFileName,
                                  const QString &portNumber)
{
    if (m_process->state() != QProcess::NotRunning) {
        const QString message =
            QStringLiteral("A flashing operation is already running.");
        setStatus(message, m_progress);
        emit flashingFinished(false, message);
        return;
    }

    m_cancelRequested = false;
    m_terminalErrorReported = false;
    m_recentProcessOutput.clear();
    m_workDirectory = QFileInfo(workDirectory).absoluteFilePath();
    m_commandQueue.clear();

    if (!QFileInfo(m_workDirectory).isDir()) {
        const QString message =
            QStringLiteral("The flashing work directory does not exist.");
        setStatus(message, 0);
        emit flashingFinished(false, message);
        return;
    }

    const QFileInfo imageInfo(imageFileName);
    const QString imagePath = imageInfo.isAbsolute()
        ? imageInfo.absoluteFilePath()
        : QDir(m_workDirectory).filePath(imageFileName);
    if (!QFileInfo::exists(imagePath)) {
        const QString message =
            QStringLiteral("선택한 이미지 파일이 존재하지 않습니다: %1")
                .arg(imageFileName);
        setStatus(message, 0);
        emit flashingFinished(false, message);
        return;
    }
    m_imageFilePath = QFileInfo(imagePath).absoluteFilePath();
    const QString normalizedDeviceId = deviceId.trimmed().toLower();
    m_currentDeviceIsAiG =
        normalizedDeviceId == QStringLiteral("ai-g")
        || normalizedDeviceId == QStringLiteral("topst ai-g");
    m_currentDeviceIsD3G =
        normalizedDeviceId == QStringLiteral("d3-g")
        || normalizedDeviceId == QStringLiteral("topst d3-g");
    m_currentDeviceIsVcpG =
        normalizedDeviceId == QStringLiteral("vcp-g")
        || normalizedDeviceId == QStringLiteral("topst vcp-g");
    m_aiPortNumber = portNumber.trimmed();
    m_vcpPortNumber = portNumber.trimmed();
    m_vcpPortNumberSent = false;
    const FwdnToolDefinition toolDefinition =
        FwdnToolResolver::definitionForDevice(deviceId);
    if (!toolDefinition.isValid()) {
        const QString message =
            QStringLiteral("지원하지 않는 보드입니다: %1").arg(deviceId);
        setStatus(message, 0);
        emit flashingFinished(false, message);
        return;
    }

    m_fwdnExecutable = FwdnToolResolver::bundledExecutable(
        deviceId, QCoreApplication::applicationDirPath());
    if (!QFileInfo(m_fwdnExecutable).isFile()) {
        const QString message =
            QStringLiteral(
                "FWDN 실행 파일을 찾을 수 없습니다.\n"
                "번들 경로: %1")
                .arg(QDir::toNativeSeparators(m_fwdnExecutable));
        setStatus(message, 0);
        emit flashingFinished(false, message);
        return;
    }

    m_supportDirectory = FwdnToolResolver::resolveSupportDirectory(
        toolDefinition, m_workDirectory, imagePath);
    if (m_supportDirectory.isEmpty()) {
        const QStringList missing = FwdnToolResolver::missingSupportFiles(
            toolDefinition, m_workDirectory);
        const QString message = QStringLiteral(
            "선택한 이미지 패키지의 부트 파일이 부족합니다.\n"
            "경로: %1\n누락: %2")
                .arg(QDir::toNativeSeparators(m_workDirectory),
                     missing.isEmpty()
                         ? toolDefinition.supportFiles.join(
                               QStringLiteral(", "))
                         : missing.join(QStringLiteral(", ")));
        setStatus(message, 0);
        emit flashingFinished(false, message);
        return;
    }

    qDebug() << "Using FWDN executable:" << m_fwdnExecutable;
    qDebug() << "Using FWDN support directory:" << m_supportDirectory;

    m_processProgram = m_fwdnExecutable;
    m_processArgumentPrefix.clear();
    m_usesConsoleCapture = false;
#ifdef Q_OS_WIN
    const QString consoleCaptureRunner =
        QDir(QCoreApplication::applicationDirPath())
            .filePath(QStringLiteral("TopstFwdnPty.exe"));
    if ((normalizedDeviceId == QStringLiteral("ai-g")
         || normalizedDeviceId == QStringLiteral("topst ai-g"))
        && QFileInfo::exists(consoleCaptureRunner)) {
        m_processProgram = consoleCaptureRunner;
        m_processArgumentPrefix = {
            QStringLiteral("--cwd"),
            m_supportDirectory,
            QStringLiteral("--"),
            m_fwdnExecutable
        };
        m_usesConsoleCapture = true;
        qDebug() << "Using FWDN console capture:" << consoleCaptureRunner;
    }
#endif

#ifdef Q_OS_LINUX
    // FWDN writes progress through stdio. When stdout/stderr are pipes rather
    // than a terminal, libc may buffer that output for a long time. Disable
    // both buffers so QProcess receives each update as soon as FWDN emits it.
    // Keep the direct execution path as a fallback for minimal distributions.
    const QString stdbufExecutable =
        QStandardPaths::findExecutable(QStringLiteral("stdbuf"));
    if (!stdbufExecutable.isEmpty()) {
        m_processProgram = stdbufExecutable;
        m_processArgumentPrefix = {
            QStringLiteral("--output=0"),
            QStringLiteral("--error=0"),
            m_fwdnExecutable
        };
        qDebug() << "Using unbuffered FWDN output:" << stdbufExecutable;
    }
#endif

    // Support files remain relative to the selected support directory: the
    // extracted package for official images, or the bundled tool directory
    // for custom images. The executable itself always comes from app tools.
    QString errorMessage;
    if (!enqueueCommandsForDevice(deviceId, imagePath, &errorMessage)) {
        setStatus(errorMessage, 0);
        emit flashingFinished(false, errorMessage);
        return;
    }

    m_totalSteps = m_commandQueue.size();
    m_currentStep = 0;
    setBusy(true);

    setStatus("플래싱 준비 중...", 0);
    runNextCommand();
}

void FwdnManager::cancelFlashing()
{
    if (!m_busy)
        return;

    m_cancelRequested = true;
    m_commandQueue.clear();

    if (m_process->state() != QProcess::NotRunning) {
        m_process->kill();
        return;
    }

    m_cancelRequested = false;
    setStatus("플래싱이 취소되었습니다.", 0);
    setBusy(false);
    emit flashingCanceled();
}

void FwdnManager::resetState()
{
    if (m_busy)
        return;

    m_commandQueue.clear();
    m_outputParser.reset();
    m_totalSteps = 0;
    m_currentStep = 0;
    setStatus(QString(), 0);
}

bool FwdnManager::enqueueCommandsForDevice(const QString &deviceId,
                                            const QString &imageFileName,
                                            QString *errorMessage)
{
    const QString normalizedId = deviceId.trimmed().toLower();

    if (normalizedId == QStringLiteral("d3-g")
        || normalizedId == QStringLiteral("topst d3-g")) {
        return enqueueD3GCommands(imageFileName, errorMessage);
    }

    if (normalizedId == QStringLiteral("ai-g")
        || normalizedId == QStringLiteral("topst ai-g")) {
        return enqueueAIGCommands(imageFileName, errorMessage);
    }

    if (normalizedId == QStringLiteral("vcp-g")
        || normalizedId == QStringLiteral("topst vcp-g")) {
        return enqueueVCPGCommands(imageFileName, errorMessage);
    }

    *errorMessage = QStringLiteral("지원하지 않는 보드입니다: %1").arg(deviceId);
    return false;
}

bool FwdnManager::enqueueD3GCommands(const QString &imageFileName,
                                      QString *errorMessage)
{
    if (imageFileName.isEmpty()) {
        *errorMessage = QStringLiteral("D3-G FAI 파일이 선택되지 않았습니다.");
        return false;
    }

    m_commandQueue.enqueue(
        QStringList() << "--fwdn" << "boot-firmware/fwdn.json");
    m_commandQueue.enqueue(
        QStringList() << "--storage" << "emmc" << "--low-format");
    m_commandQueue.enqueue(
        QStringList() << "-w" << "boot-firmware/boot.single.json");
    m_commandQueue.enqueue(
        QStringList() << "-w" << imageFileName
                      << "--storage" << "emmc"
                      << "--area" << "user");
    return true;
}

bool FwdnManager::enqueueAIGCommands(const QString &imageFileName,
                                       QString *errorMessage)
{
    if (imageFileName.isEmpty()) {
        *errorMessage = QStringLiteral("AI-G FAI 파일이 선택되지 않았습니다.");
        return false;
    }
    if (!isValidFwdnPort(m_aiPortNumber)) {
        *errorMessage = QStringLiteral(
            "AI-G에 연결된 USB COM 포트를 선택하세요.");
        return false;
    }

    m_commandQueue.enqueue(
        QStringList() << "--fwdn" << "boot-firmware/tcc750x_fwdn.json"
                      << "--port" << m_aiPortNumber);
    m_commandQueue.enqueue(
        QStringList() << "--fwdn" << "boot-firmware/tcc750x_fwdn.json"
                      << "--low-format"
                      << "--storage" << "emmc"
                      << "--area" << "user"
                      << "--port" << m_aiPortNumber);
    m_commandQueue.enqueue(
        QStringList() << "--fwdn" << "boot-firmware/tcc750x_fwdn.json"
                      << "--write" << "boot-firmware/tcc750x_boot.json"
                      << "--port" << m_aiPortNumber);
    m_commandQueue.enqueue(
        QStringList() << "--fwdn" << "boot-firmware/tcc750x_fwdn.json"
                      << "--write" << imageFileName
                      << "--storage" << "emmc"
                      << "--area" << "user"
                      << "--port" << m_aiPortNumber);
    return true;
}

bool FwdnManager::enqueueVCPGCommands(const QString &imageFileName,
                                       QString *errorMessage)
{
    if (imageFileName.isEmpty()) {
        *errorMessage =
            QStringLiteral("VCP-G ROM 파일이 선택되지 않았습니다.");
        return false;
    }
    if (!isValidFwdnPort(m_vcpPortNumber)) {
        *errorMessage = QStringLiteral(
            "VCP-G에 연결된 USB COM 포트를 선택하세요.");
        return false;
    }

    const QString helperFile = QStringLiteral("vcp_fwdn.rom");
    const QString helperPath = QDir(m_supportDirectory).filePath(helperFile);
    if (!QFileInfo::exists(helperPath)) {
        *errorMessage =
            QStringLiteral("VCP-G 필수 파일이 없습니다: %1")
                .arg(helperFile);
        return false;
    }

    m_commandQueue.enqueue(
        QStringList() << "--write" << imageFileName
                      << "--fwdn" << helperPath);
    return true;
}

void FwdnManager::runNextCommand()
{
    if (m_commandQueue.isEmpty()) {
        setBusy(false);
        setStatus("모든 작업이 완료되었습니다!", 100);
        emit flashingFinished(true, "플래싱 성공");
        return;
    }

    QStringList args = m_commandQueue.dequeue();
    m_currentStep++;
    m_outputParser.reset();
    m_terminalErrorReported = false;
    m_recentProcessOutput.clear();

    const int writeOptionIndex = args.indexOf(QStringLiteral("--write"));
    const int shortWriteOptionIndex = args.indexOf(QStringLiteral("-w"));
    const int imageArgumentIndex = writeOptionIndex >= 0
        ? writeOptionIndex + 1
        : (shortWriteOptionIndex >= 0 ? shortWriteOptionIndex + 1 : -1);
    m_currentCommandWritesImage =
        imageArgumentIndex > 0 && imageArgumentIndex < args.size()
        && QFileInfo(args.at(imageArgumentIndex)).absoluteFilePath().compare(
               m_imageFilePath, Qt::CaseInsensitive) == 0;
    if (m_currentCommandWritesImage) {
        m_outputParser.begin(
            m_currentDeviceIsVcpG
                ? FwdnOutputParser::Mode::Vcp
                : FwdnOutputParser::Mode::Standard,
            QFileInfo(m_imageFilePath).size());
    }

    // Use a fresh QProcess for every FWDN command. This keeps a delayed final
    // progress update from the previous boot write from being consumed as the
    // first output of the user-image write.
    if (m_process) {
        m_process->disconnect(this);
        m_process->deleteLater();
    }
    createProcess();
    m_process->setWorkingDirectory(m_supportDirectory);

    if (m_currentCommandWritesImage) {
        if (m_currentDeviceIsVcpG) {
            setStatus(
                QStringLiteral(
                    "VCP-G Firmware Download Mode 장치를 기다리는 중입니다. "
                    "FWDN/RESET 순서와 USB 연결을 확인하세요."),
                0);
        } else {
            setStatus(QStringLiteral("이미지 플래싱 중... 0%"), 0);
        }
    } else {
        setStatus(QStringLiteral("플래싱 준비 중... (%1/%2)")
                      .arg(m_currentStep)
                      .arg(m_totalSteps),
                  0);
    }

    qDebug() << "Executing:" << m_fwdnExecutable << args;
    QStringList processArguments = m_processArgumentPrefix;
    processArguments.append(args);
    m_process->start(m_processProgram, processArguments);
}

void FwdnManager::onProcessStarted()
{
    auto *startedProcess = qobject_cast<QProcess *>(sender());
    if (!startedProcess || startedProcess != m_process
        || !m_currentDeviceIsVcpG || m_vcpPortNumberSent)
        return;

    const QByteArray input = m_vcpPortNumber.toLatin1() + "\r\n";
    if (startedProcess->write(input) < 0) {
        startedProcess->kill();
        const QString message = QStringLiteral(
            "VCP-G COM 포트 번호를 FWDN에 전달하지 못했습니다.");
        setStatus(message, 0);
        setBusy(false);
        emit flashingFinished(false, message);
        return;
    }

    m_vcpPortNumberSent = true;
    qDebug().noquote()
        << QStringLiteral("VCP-G selected %1")
               .arg(portDisplayName(m_vcpPortNumber));
    setStatus(
        QStringLiteral(
            "VCP-G %1으로 Firmware Download 준비 중입니다...")
            .arg(portDisplayName(m_vcpPortNumber)),
        0);
}

void FwdnManager::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    auto *finishedProcess = qobject_cast<QProcess *>(sender());
    if (!finishedProcess || finishedProcess != m_process)
        return;

    // QProcess can report finished while the last bytes are still waiting in
    // its channel buffers. Consume them under the command that produced them
    // before advancing to the next command.
    consumeProcessOutput(finishedProcess);
    if (const auto progress = m_outputParser.finish()) {
        setStatus(QStringLiteral("이미지 플래싱 중... %1%")
                      .arg(*progress),
                  *progress);
    }

    if (m_cancelRequested) {
        m_cancelRequested = false;
        setStatus("플래싱이 취소되었습니다.", 0);
        setBusy(false);
        emit flashingCanceled();
        return;
    }

    if (m_terminalErrorReported)
        return;

    if (exitCode != 0 || exitStatus == QProcess::CrashExit) {
        setBusy(false);
        m_commandQueue.clear();
        QString message = exitStatus == QProcess::CrashExit
            ? QStringLiteral("FWDN process crashed (exit code %1).")
                  .arg(exitCode)
            : QStringLiteral("FWDN process failed (exit code %1).")
                  .arg(exitCode);
        const QString detail = recentProcessError();
        if (!detail.isEmpty())
            message += QStringLiteral("\n") + detail;
        qCritical().noquote() << message;
        setStatus(message, 0);
        emit flashingFinished(false, message);
        return;
    }

    // 현재 명령어가 성공했으므로 큐에서 다음 명령어 실행
    runNextCommand();
}

void FwdnManager::onProcessReadyRead()
{
    auto *readyProcess = qobject_cast<QProcess *>(sender());
    if (!readyProcess || readyProcess != m_process)
        return;

    consumeProcessOutput(readyProcess);
}

void FwdnManager::consumeProcessOutput(QProcess *process)
{
    const QByteArray output =
        process->readAllStandardOutput()
        + process->readAllStandardError();
    QString text = m_usesConsoleCapture
        ? QString::fromUtf8(output)
        : QString::fromLocal8Bit(output);
    if (m_usesConsoleCapture) {
        static const QRegularExpression terminalEscapeExpression(
            QStringLiteral(
                R"(\x1B(?:\[[0-?]*[ -/]*[@-~]|\][^\x07]*(?:\x07|\x1B\\)|[@-_]))"));
        text.remove(terminalEscapeExpression);
    }
    if (text.isEmpty())
        return;

    rememberProcessOutput(text);
    qInfo().noquote() << "FWDN Output:" << text;
    processCapturedOutput(text);
}

void FwdnManager::processCapturedOutput(QString text)
{
    if (m_currentDeviceIsVcpG && !m_terminalErrorReported
        && FwdnOutputParser::indicatesVcpUsbConnectionRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "VCP-G FWDN용 USB Type-C 케이블 연결 상태를 확인하세요."),
            0);
        emit vcpUsbConnectionRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsVcpG && !m_terminalErrorReported
        && FwdnOutputParser::indicatesVcpConnectionRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "VCP-G 전원, 부트 모드 및 COM 포트를 확인하세요."),
            0);
        emit vcpConnectionRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsVcpG && !m_terminalErrorReported
        && FwdnOutputParser::indicatesVcpFwdnFailure(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "VCP-G FWDN에 실패했습니다."),
            0);
        emit vcpFwdnFailed();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsD3G && !m_terminalErrorReported
        && FwdnOutputParser::indicatesD3ConnectionRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "D3-G 전원, FWDN용 USB Type-C 케이블 및 부트 모드를 확인하세요."),
            0);
        emit d3ConnectionRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsD3G && !m_terminalErrorReported
        && FwdnOutputParser::indicatesD3BootModeRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "D3-G가 Firmware Download Mode로 인식되지 않았습니다."),
            0);
        emit d3BootModeRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsAiG && !m_terminalErrorReported
        && FwdnOutputParser::indicatesAiUsbConnectionRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "AI-G FWDN용 USB Type-C 포트를 열지 못했습니다."),
            0);
        emit aiUsbConnectionRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsAiG && !m_terminalErrorReported
        && FwdnOutputParser::indicatesAiConnectionRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "AI-G TCP 수신 연결이 끊겼습니다."),
            0);
        emit aiConnectionRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsAiG && !m_terminalErrorReported
        && FwdnOutputParser::indicatesAiNetworkRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "AI-G TCP 소켓 연결에 실패했습니다."),
            0);
        emit aiNetworkRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (m_currentDeviceIsAiG && !m_terminalErrorReported
        && FwdnOutputParser::indicatesAiBootModeRequired(
            m_recentProcessOutput)) {
        m_terminalErrorReported = true;
        m_commandQueue.clear();
        m_outputParser.reset();
        setBusy(false);
        setStatus(
            QStringLiteral(
                "AI-G가 Firmware Download Mode로 인식되지 않았습니다."),
            0);
        emit aiBootModeRequired();
        if (m_process->state() != QProcess::NotRunning)
            m_process->kill();
        return;
    }

    if (const auto progress = m_outputParser.feed(std::move(text))) {
        qDebug() << "Applying image write progress:" << *progress;
        setStatus(QStringLiteral("이미지 플래싱 중... %1%")
                      .arg(*progress),
                  *progress);
    }
}

void FwdnManager::onProcessError(QProcess::ProcessError error)
{
    auto *failedProcess = qobject_cast<QProcess *>(sender());
    if (failedProcess && failedProcess != m_process)
        return;
    if (m_cancelRequested)
        return;

    if (m_terminalErrorReported)
        return;
    m_terminalErrorReported = true;

    setBusy(false);
    m_commandQueue.clear();
    QString message = processErrorDescription(error);
    if (failedProcess && !failedProcess->errorString().isEmpty()) {
        message += QStringLiteral("\nSystem error: %1")
                       .arg(failedProcess->errorString());
    }
    const QString detail = recentProcessError();
    if (!detail.isEmpty())
        message += QStringLiteral("\n") + detail;
    qCritical().noquote() << message;
    setStatus(message, 0);
    emit flashingFinished(false, message);
}

void FwdnManager::rememberProcessOutput(const QString &text)
{
    m_recentProcessOutput.append(text);
    constexpr qsizetype MaximumRememberedOutput = 16 * 1024;
    if (m_recentProcessOutput.size() > MaximumRememberedOutput) {
        m_recentProcessOutput = m_recentProcessOutput.right(
            MaximumRememberedOutput);
    }
}

QString FwdnManager::recentProcessError() const
{
    QString normalized = m_recentProcessOutput;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    normalized.replace(QChar('\r'), QChar('\n'));
    const QStringList lines = normalized.split(
        QChar('\n'), Qt::SkipEmptyParts);

    QStringList relevant;
    static const QRegularExpression errorExpression(
        QStringLiteral("(error|failed|failure|cannot|mandatory|invalid)"),
        QRegularExpression::CaseInsensitiveOption);
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()
            && errorExpression.match(trimmed).hasMatch()) {
            relevant.append(trimmed);
        }
    }
    if (relevant.isEmpty()) {
        const qsizetype start = qMax<qsizetype>(0, lines.size() - 3);
        for (qsizetype index = start; index < lines.size(); ++index) {
            const QString trimmed = lines.at(index).trimmed();
            if (!trimmed.isEmpty())
                relevant.append(trimmed);
        }
    }
    if (relevant.size() > 4)
        relevant = relevant.sliced(relevant.size() - 4);

    QString result = relevant.join(QChar('\n'));
    if (result.size() > 1200)
        result = result.right(1200);
    return result.isEmpty()
        ? QString()
        : QStringLiteral("Recent FWDN output:\n%1").arg(result);
}

QString FwdnManager::processErrorDescription(
    QProcess::ProcessError error) const
{
    switch (error) {
    case QProcess::FailedToStart:
        return QStringLiteral(
            "FWDN failed to start. Check that the executable exists and can be run.");
    case QProcess::Crashed:
        return QStringLiteral("FWDN crashed while flashing.");
    case QProcess::Timedout:
        return QStringLiteral("FWDN timed out while flashing.");
    case QProcess::WriteError:
        return QStringLiteral("Failed to send data to the FWDN process.");
    case QProcess::ReadError:
        return QStringLiteral("Failed to read output from the FWDN process.");
    case QProcess::UnknownError:
        return QStringLiteral("An unknown FWDN process error occurred.");
    }
    return QStringLiteral("An unknown FWDN process error occurred.");
}

void FwdnManager::setStatus(const QString &message, int progressValue)
{
    if (m_statusMessage != message) {
        m_statusMessage = message;
        emit statusMessageChanged();
    }
    if (m_progress != progressValue) {
        m_progress = progressValue;
        emit progressChanged();
    }
}

void FwdnManager::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

int FwdnManager::progress() const { return m_progress; }
QString FwdnManager::statusMessage() const { return m_statusMessage; }
bool FwdnManager::busy() const { return m_busy; }
