// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import "Translations.js" as Translations

Window {
    id: appWindow
    width: 910
    height: 610
    minimumWidth: 910
    minimumHeight: 610
    visible: true
    title: "TOPST Imager v" + Qt.application.version
    color: canvasColor

    // 전역 상태 변수: 현재 진행 중인 단계 (0:디바이스 ~ 4:완료)
    property int currentStep: 0
    property int selectedDeviceIndex: -1
    property int selectedOSIndex: -1
    property int selectedVersionIndex: -1
    property int flashSetupStep: 1
    property string preparedDeviceId: ""
    property string preparedWorkDirectory: ""
    property string preparedImageFileName: ""
    property bool reusePreparedFlash: false
    property int pendingErrorMainStep: -1
    property int pendingErrorFlashStep: -1
    property string pendingErrorRecoveryMode: ""
    property bool customImageMode: false
    property string uiLanguage: AppSettings.language
    function t(key) {
        return Translations.text(uiLanguage, key)
    }
    function numberedStep(number, key) {
        return Translations.numberedStep(uiLanguage, number, t(key));
    }
    function localizedCatalogText(value) {
        return Translations.catalogText(uiLanguage, value);
    }
    function localizedBackendMessage(value) {
        return Translations.backendMessage(uiLanguage, value);
    }
    function showOperationError(message, retryMode, mainStep, flashStep,
                                recoveryMode) {
        if (!message || message.length === 0)
            return;
        recoveryStepTimer.stop();
        pendingErrorMainStep = mainStep;
        pendingErrorFlashStep = flashStep;
        pendingErrorRecoveryMode = recoveryMode;
        operationError.close();
        operationError.message = message;
        operationError.retryMode = retryMode;
        operationError.recoveryStepReached = false;
        operationError.countdownSeconds = mainStep >= 0 || flashStep >= 0
            ? 3 : 0;
        operationError.open();
        if (operationError.countdownSeconds > 0)
            recoveryStepTimer.start();
    }
    function moveToPendingErrorStep() {
        if (pendingErrorMainStep >= 0)
            goToMainStep(pendingErrorMainStep);
        if (pendingErrorFlashStep >= 0)
            goToFlashSetupStep(pendingErrorFlashStep);

        if (pendingErrorRecoveryMode === "ai-boot")
            SerialPortManager.refresh();
        else if (pendingErrorRecoveryMode === "ai-network")
            AiNetworkManager.refresh();
        else if (pendingErrorRecoveryMode === "d3-boot")
            DeviceManager.refresh();
        else if (pendingErrorRecoveryMode === "vcp-connection")
            SerialPortManager.refresh();

        pendingErrorMainStep = -1;
        pendingErrorFlashStep = -1;
        pendingErrorRecoveryMode = "";
        operationError.recoveryStepReached = true;
    }
    property var customImageInfo: ({
            valid: false,
            file_name: "",
            file_path: "",
            image_file: "",
            work_directory: "",
            file_size: 0
        })
    readonly property bool customImageIsValid: customImageInfo.valid === true
    readonly property bool customImageUsesRom: selectedDevice && selectedDevice.device_id.toLowerCase() === "vcp-g"
    function clearCustomImage() {
        customImageMode = false;
        customImageInfo = ({
                valid: false,
                file_name: "",
                file_path: "",
                image_file: "",
                work_directory: "",
                file_size: 0
            });
    }

    function openCustomImageDialog() {
        if (!selectedDevice)
            return;
        customImageDialog.open();
    }

    function selectCustomImageMode() {
        if (!selectedDevice)
            return;
        selectedOSIndex = -1;
        customImageMode = true;
        selectedVersionIndex = customImageIsValid ? 0 : -1;
    }

    function openCustomImagePage() {
        selectCustomImageMode();
        goToMainStep(2);
    }

    function applyCustomImage(fileUrl) {
        if (!selectedDevice)
            return;
        const info = LocalImageManager.inspectImage(selectedDevice.device_id, fileUrl);
        if (!info.valid) {
            showOperationError(info.error, "", -1, -1, "");
            return;
        }

        customImageInfo = info;
        customImageMode = true;
        selectedOSIndex = -1;
        selectedVersionIndex = 0;
    }

    function goToMainStep(step) {
        const nextStep = Math.max(0, Math.min(4, step));
        if (currentStep === 3 && nextStep !== 3) {
            SerialPortManager.releaseTemporaryAccess();
            D3UsbAccess.releaseTemporaryAccess();
        }
        if (nextStep !== 3)
            reusePreparedFlash = false;
        currentStep = nextStep;
    }

    function goToFlashSetupStep(step) {
        const lastStep = appWindow.selectedDeviceFlashStepCount;
        const nextStep = Math.max(1, Math.min(lastStep, step));
        flashSetupStep = nextStep;
    }

    function driverGuideForDevice(deviceId) {
        switch (deviceId) {
        case "d3-g":
            return appWindow.t("driverD3");
        case "ai-g":
            return appWindow.t("driverAi");
        default:
            return appWindow.t("driverDefault");
        }
    }

    function connectionGuideForDevice(deviceId) {
        switch (deviceId) {
        case "d3-g":
            return appWindow.t("connectionD3");
        case "ai-g":
            return appWindow.t("connectionAi");
        case "vcp-g":
            return appWindow.t("connectionVcp");
        default:
            return appWindow.t("connectionDefault");
        }
    }

    function flashGuideForDevice(deviceId) {
        switch (deviceId) {
        case "vcp-g":
            return appWindow.t("flashVcp");
        case "d3-g":
        case "ai-g":
            return appWindow.t("flashEmmc");
        default:
            return appWindow.t("flashDefault");
        }
    }

    function beginFlashPipeline() {
        if (!selectedDevice || !selectedVersion || (!appWindow.selectedDeviceIsVcpG && !deviceIsConnected(selectedDevice.device_id)))
            return;
        if ((appWindow.selectedDeviceIsAiG || appWindow.selectedDeviceIsVcpG)
            && SerialPortManager.permissionSetupSupported
            && !SerialPortManager.selectedPortAccessible) {
            return;
        }
        D3UsbAccess.refresh();
        if (selectedDeviceIsD3G && D3UsbAccess.permissionSetupSupported
            && (!D3UsbAccess.selectedPortAccessible || D3UsbAccess.permissionOperationBusy))
            return;
        Flasher.resetState();
        goToFlashSetupStep(appWindow.selectedDeviceFlashStepCount);

        if (reusePreparedFlash
            && preparedDeviceId.toLowerCase() === selectedDevice.device_id.toLowerCase()
            && preparedWorkDirectory.length > 0
            && preparedImageFileName.length > 0) {
            reusePreparedFlash = false;
            tryStartPreparedFlash();
            return;
        }

        reusePreparedFlash = false;
        preparedDeviceId = "";
        preparedWorkDirectory = "";
        preparedImageFileName = "";

        if (customImageMode) {
            preparedDeviceId = selectedDevice.device_id;
            preparedWorkDirectory = selectedVersion.work_directory;
            preparedImageFileName = selectedVersion.image_file;
            tryStartPreparedFlash();
            return;
        }

        PackageManager.preparePackage(selectedDevice.device_id, selectedVersion);
    }

    function tryStartPreparedFlash() {
        if (!preparedDeviceId || !preparedWorkDirectory || !preparedImageFileName)
            return;
        const normalizedDeviceId = preparedDeviceId.toLowerCase();
        if (normalizedDeviceId !== "vcp-g" && !deviceIsConnected(preparedDeviceId)) {
            handlePreparedDeviceDisconnected(normalizedDeviceId);
            return;
        }

        D3UsbAccess.refresh();
        if (normalizedDeviceId === "d3-g" && D3UsbAccess.permissionSetupSupported
            && (!D3UsbAccess.selectedPortAccessible || D3UsbAccess.permissionOperationBusy)) {
            reusePreparedFlash = true;
            goToFlashSetupStep(d3BootModeStep);
            return;
        }
        Flasher.startFlashing(preparedDeviceId, preparedWorkDirectory, preparedImageFileName, (preparedDeviceId.toLowerCase() === "ai-g" || preparedDeviceId.toLowerCase() === "vcp-g") ? SerialPortManager.selectedPortNumber : "");
    }

    function handlePreparedDeviceDisconnected(normalizedDeviceId) {
        reusePreparedFlash = true;
        if (normalizedDeviceId === "d3-g") {
            showOperationError(
                appWindow.t("d3ConnectionRequired"), "",
                3, appWindow.d3BootModeStep, "d3-boot");
        } else if (normalizedDeviceId === "ai-g") {
            showOperationError(
                appWindow.t("aiNetworkRequired"), "",
                3, 1, "ai-network");
        } else {
            showOperationError(
                appWindow.connectionGuideForDevice(normalizedDeviceId),
                "", 3, 2, "");
        }
    }

    // 보드, 운영체제, 버전 데이터는 data/os-list.json에서만 관리합니다.
    readonly property var devices: OsCatalog.devices
    readonly property var connectedDeviceIds: DeviceManager.connectedDeviceIds

    readonly property bool simulatedAiGConnected: {
        const ids = connectedDeviceIds;
        for (let i = 0; i < ids.length; ++i) {
            if (ids[i].toLowerCase() === "ai-g")
                return true;
        }
        return false;
    }

    function deviceIsConnected(deviceId) {
        if (deviceId.toLowerCase() === "ai-g")
            return appWindow.simulatedAiGConnected || AiNetworkManager.ready;
        const ids = connectedDeviceIds;
        for (let i = 0; i < ids.length; ++i) {
            if (ids[i].toLowerCase() === deviceId.toLowerCase())
                return true;
        }
        return false;
    }

    readonly property var selectedDevice: selectedDeviceIndex >= 0 && selectedDeviceIndex < devices.length ? devices[selectedDeviceIndex] : null
    readonly property bool selectedDeviceIsAiG: selectedDevice !== null && selectedDevice.device_id.toLowerCase() === "ai-g"
    readonly property bool selectedDeviceIsD3G: selectedDevice !== null && selectedDevice.device_id.toLowerCase() === "d3-g"
    readonly property bool selectedDeviceIsVcpG: selectedDevice !== null && selectedDevice.device_id.toLowerCase() === "vcp-g"
    readonly property bool d3DriverStepEnabled: Qt.platform.os === "windows"
    readonly property int d3BootModeStep: d3DriverStepEnabled ? 2 : 1
    readonly property int selectedDeviceFlashStepCount: selectedDeviceIsD3G
        ? (d3DriverStepEnabled ? 3 : 2)
        : (selectedDeviceIsVcpG ? 2 : 3)

    readonly property var availableOperatingSystems: selectedDevice ? selectedDevice.categories : []
    readonly property var selectedOperatingSystem: customImageMode ? ({
            category_name: appWindow.t("customImage"),
            description: customImageUsesRom ? appWindow.t("localRom") : appWindow.t("localFai"),
            os_list: []
        }) : (selectedOSIndex >= 0 && selectedOSIndex < availableOperatingSystems.length ? availableOperatingSystems[selectedOSIndex] : null)
    readonly property var customVersion: customImageMode && customImageIsValid ? ({
            os_id: "custom-local-image",
            name: customImageInfo.file_name,
            version: customImageInfo.file_name,
            description: customImageInfo.file_path,
            image_file: customImageInfo.image_file,
            work_directory: customImageInfo.work_directory,
            download_size: 0,
            extract_size: customImageInfo.file_size,
            release_date: "",
            local_image: true
        }) : null
    readonly property var availableVersions: customVersion ? [customVersion] : (selectedOperatingSystem && selectedOperatingSystem.os_list ? selectedOperatingSystem.os_list : [])
    readonly property var selectedVersion: selectedVersionIndex >= 0 && selectedVersionIndex < availableVersions.length ? availableVersions[selectedVersionIndex] : null
    readonly property bool customFlashActive: customImageMode || (selectedVersion !== null && selectedVersion.local_image === true)
    function catalogImageUrl(iconUrl) {
        if (!iconUrl)
            return "";
        const value = iconUrl.toString();
        if (value.startsWith("qrc:") || value.startsWith("file:") || value.startsWith("http:") || value.startsWith("https:"))
            return value;
        return Qt.resolvedUrl(value);
    }
    readonly property var stepNames: [appWindow.t("deviceSelect"), appWindow.t("osSelect"), customImageMode ? appWindow.t("imageFileSelect") : appWindow.t("versionSelect"), appWindow.t("flashing"), appWindow.t("complete")]

    readonly property bool darkMode: Application.styleHints.colorScheme === Qt.ColorScheme.Dark
    property color canvasColor: darkMode ? "#1F1F1F" : "#FFFFFF"
    property color sidebarColor: darkMode ? "#181818" : "#FFFFFF"
    property color brandColor: darkMode ? "#FFFFFF" : "#1F1F1F"
    property color cardColor: darkMode ? "#252526" : "#FFFFFF"
    property color borderColor: darkMode ? "#3C3C3C" : "#E5E5E5"
    property color titleColor: darkMode ? "#CCCCCC" : "#1F1F1F"
    property color bodyColor: darkMode ? "#CCCCCC" : "#333333"
    property color mutedColor: darkMode ? "#9D9D9D" : "#6B6B6B"
    property color inactiveColor: darkMode ? "#3C3C3C" : "#E8E8E8"
    property color inactiveNumberColor: darkMode ? "#CCCCCC" : "#595959"
    property color activeTextColor: darkMode ? "#4DAAFC" : "#005A9E"
    property color activeColor: darkMode ? "#4DAAFC" : "#0078D4"
    property color bootHoldColor: darkMode ? "#2388DC" : "#005A9E"
    property color completedTextColor: darkMode ? "#75BEFF" : "#005A9E"
    property color completedIndicatorColor: darkMode ? "#0E639C" : "#0078D4"
    property color accentColor: "#0078D4"
    property color dangerColor: darkMode ? "#A1260D" : "#B91C1C"
    property color successColor: darkMode ? "#4EC96B" : "#107C10"
    property color disconnectedColor: darkMode ? "#D19A66" : "#A15C00"
    property color accentForegroundColor: "#FFFFFF"
    property color progressColor: "#0078D4"

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ==========================================
        // [좌측 영역] 사이드바 (단계 표시기)
        // ==========================================
        Sidebar {
            host: appWindow
            onOpenSettingsRequested: settingsPopup.open()
        }

        // ==========================================
        // [우측 영역] 메인 콘텐츠 및 하단 네비게이션
        // ==========================================
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "transparent"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 40
                spacing: 20

                // 1. 단계별 제목
                Text {
                    text: stepNames[currentStep]
                    color: appWindow.titleColor
                    font.pixelSize: 24
                    font.bold: true
                }

                // 2. 단계별 화면 전환 영역 (StackLayout)
                StackLayout {
                    id: mainStepStack
                    currentIndex: currentStep
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    // [Step 0] 디바이스 선택 화면
                    DeviceSelectionPage {
                        host: appWindow
                    }

                    // [Step 1] 운영체제 선택 화면
                    OperatingSystemSelectionPage {
                        host: appWindow
                    }

                    // [Step 2] 버전 선택 화면
                    ImageSelectionPage {
                        host: appWindow
                        onWriteRequested: writeWarning.open()
                    }

                    // [Step 3] 플래싱 진행 화면
                    FlashSetupPage {
                        host: appWindow
                    }

                    // [Step 4] 완료 화면
                    CompletionPage {
                        host: appWindow
                    }
                }

                // 3. 하단 네비게이션 버튼 (이전 / 다음)
                RowLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignRight
                    spacing: 8

                    Item {
                        Layout.fillWidth: true
                    }

                    // '이전' 버튼
                    Button {
                        id: previousButton
                        HoverHandler {
                            enabled: parent.enabled
                            cursorShape: Qt.PointingHandCursor
                        }
                        text: appWindow.t("back")
                        visible: currentStep > 0 && currentStep <= 3
                        enabled: true
                        Layout.preferredWidth: 100
                        Layout.preferredHeight: 40

                        background: Rectangle {
                            // 1. 현재 버튼이 쓰기(Step 2)인지 일반(나머지)인지 먼저 판단
                            // 2. parent.hovered가 true(마우스가 올라감)일 때 더 밝은 색으로 변경
                            color: !parent.enabled ? appWindow.inactiveColor : (parent.hovered ? '#ececec' : "#FFFFFF")
                            radius: 5
                            border.color: appWindow.borderColor
                            border.width: 1

                            // 부드럽게 색상이 변하도록 애니메이션 추가 (옵션)
                            Behavior on color {
                                ColorAnimation {
                                    duration: 150
                                }
                            }
                        }
                        contentItem: Text {
                            text: parent.text
                            color: parent.enabled ? appWindow.titleColor : appWindow.mutedColor
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            if (currentStep !== 3) {
                                appWindow.goToMainStep(currentStep - 1);
                            } else if (appWindow.flashSetupStep === appWindow.selectedDeviceFlashStepCount) {
                                flashCancelWarning.open();
                            } else if (appWindow.flashSetupStep > 1) {
                                appWindow.goToFlashSetupStep(appWindow.flashSetupStep - 1);
                            } else {
                                appWindow.goToMainStep(2);
                            }
                        }
                    }

                    // '다음' / '쓰기' / '완료' 버튼
                    Button {
                        HoverHandler {
                            enabled: parent.enabled
                            cursorShape: Qt.PointingHandCursor
                        }
                        text: {
                            if (currentStep === 2)
                                return appWindow.t("write");
                            if (currentStep === 4)
                                return appWindow.t("home");
                            return appWindow.t("next");
                        }

                        visible: currentStep !== 3 // 플래싱 중에는 숨김
                        enabled: {
                            if (currentStep === 0)
                                return appWindow.selectedDeviceIndex >= 0;
                            if (currentStep === 1)
                                return appWindow.selectedOSIndex >= 0 || appWindow.customImageMode;
                            if (currentStep === 2)
                                return appWindow.customImageMode ? appWindow.customImageIsValid : appWindow.selectedVersionIndex >= 0;
                            return true;
                        }
                        Layout.preferredWidth: 100
                        Layout.preferredHeight: 40

                        background: Rectangle {
                            // 1. 현재 버튼이 쓰기(Step 2)인지 일반(나머지)인지 먼저 판단
                            // 2. parent.hovered가 true(마우스가 올라감)일 때 더 밝은 색으로 변경
                            color: !parent.enabled ? appWindow.inactiveColor : (parent.hovered ? "#87e2ee" : appWindow.accentColor)
                            radius: 5

                            // 부드럽게 색상이 변하도록 애니메이션 추가 (옵션)
                            Behavior on color {
                                ColorAnimation {
                                    duration: 150
                                }
                            }
                        }
                        contentItem: Text {
                            text: parent.text
                            color: appWindow.accentForegroundColor
                            font.bold: true
                            font.pixelSize: 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        onClicked: {
                            if (currentStep === 2) {
                                writeWarning.open();
                            } else if (currentStep === 4) {
                                Flasher.resetState();
                                appWindow.goToMainStep(0);
                                selectedDeviceIndex = -1;
                                selectedOSIndex = -1;
                                selectedVersionIndex = -1;
                                appWindow.clearCustomImage();
                            } else {
                                appWindow.goToMainStep(currentStep + 1);
                            }
                        }
                    }
                }
            }
        }
    }

    CustomImageDialog {
        id: customImageDialog
        host: appWindow
    }

    WriteWarningDialog {
        id: writeWarning
        host: appWindow
    }

    FlashCancelDialog {
        id: flashCancelWarning
        host: appWindow
    }

    OperationErrorDialog {
        id: operationError
        host: appWindow
    }

    Timer {
        id: recoveryStepTimer
        objectName: "recoveryStepTimer"
        interval: 1000
        repeat: true
        onTriggered: {
            operationError.countdownSeconds--;
            if (operationError.countdownSeconds <= 0) {
                stop();
                appWindow.moveToPendingErrorStep();
            }
        }
    }

    Connections {
        target: PackageManager

        function onPackageReady(deviceId, workDirectory, imageFileName) {
            appWindow.preparedDeviceId = deviceId;
            appWindow.preparedWorkDirectory = workDirectory;
            appWindow.preparedImageFileName = imageFileName;
            appWindow.tryStartPreparedFlash();
        }

        function onPreparationFailed(message) {
            SerialPortManager.releaseTemporaryAccess();
            D3UsbAccess.releaseTemporaryAccess();
            appWindow.showOperationError(
                message, PackageManager.canRetry ? "package" : "",
                2, -1, "");
        }
    }

    Connections {
        target: Flasher

        function onFlashingFinished(success, message) {
            if (success) {
                appWindow.preparedDeviceId = "";
                appWindow.preparedWorkDirectory = "";
                appWindow.preparedImageFileName = "";
                appWindow.reusePreparedFlash = false;
                appWindow.goToMainStep(4);
            } else {
                const needsTemporaryDeviceAccess =
                    SerialPortManager.permissionSetupSupported
                    && (appWindow.selectedDeviceIsAiG
                        || appWindow.selectedDeviceIsVcpG
                        || appWindow.selectedDeviceIsD3G);
                appWindow.showOperationError(
                    message,
                    needsTemporaryDeviceAccess ? "" : "flash",
                    needsTemporaryDeviceAccess ? 3 : 2,
                    needsTemporaryDeviceAccess
                        ? (appWindow.selectedDeviceIsD3G ? appWindow.d3BootModeStep : 2) : -1,
                    "");
            }
        }

        function onAiBootModeRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("aiBootModeRequired"), "",
                3, 2, "ai-boot");
        }

        function onAiConnectionRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("aiBootModeRequired"), "",
                3, 2, "ai-boot");
        }

        function onAiUsbConnectionRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("aiUsbConnectionRequired"), "",
                3, 2, "ai-boot");
        }

        function onAiNetworkRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("aiNetworkRequired"), "",
                3, 1, "ai-network");
        }

        function onD3BootModeRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("d3ConnectionRequired"), "",
                3, appWindow.d3BootModeStep, "d3-boot");
        }

        function onD3ConnectionRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("d3ConnectionRequired"), "",
                3, appWindow.d3BootModeStep, "d3-boot");
        }

        function onVcpConnectionRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("vcpConnectionRequired"), "",
                3, 1, "vcp-connection");
        }

        function onVcpFwdnFailed() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("vcpFwdnFailed"), "",
                3, 1, "vcp-connection");
        }

        function onVcpUsbConnectionRequired() {
            appWindow.reusePreparedFlash = true;
            appWindow.showOperationError(
                appWindow.t("vcpUsbConnectionRequired"), "",
                3, 1, "vcp-connection");
        }
    }

    Connections {
        target: DriverInstaller

        function onInstallationFinished(success, message) {
            if (!success)
                appWindow.showOperationError(
                    message, "", -1, -1, "");
        }
    }

    Connections {
        target: OsCatalog

        function onErrorStringChanged() {
            if (OsCatalog.errorString.length > 0)
                appWindow.showOperationError(
                    OsCatalog.errorString, "", -1, -1, "");
        }
    }

    Connections {
        target: DeviceManager

        function onErrorStringChanged() {
            if (DeviceManager.errorString.length > 0)
                appWindow.showOperationError(
                    DeviceManager.errorString, "", -1, -1, "");
        }
    }

    Connections {
        target: SerialPortManager

        function onAccessOperationFinished(operation, success, details) {
            if (success)
                return;
            let title = operation === "release"
                ? appWindow.t("linuxPermissionReleaseFailed")
                : appWindow.t("linuxPermissionSetupFailed");
            if (details && details.length > 0)
                title += "\n\n" + details;
            appWindow.showOperationError(title, "", -1, -1, "");
        }

        function onErrorStringChanged() {
            if (SerialPortManager.errorString.length > 0)
                appWindow.showOperationError(
                    SerialPortManager.errorString, "", -1, -1, "");
        }
    }

    Connections {
        target: D3UsbAccess

        function onAccessOperationFinished(operation, success, details) {
            if (success)
                return;
            let title = operation === "release"
                ? appWindow.t("linuxPermissionReleaseFailed")
                : appWindow.t("linuxPermissionSetupFailed");
            if (details && details.length > 0)
                title += "\n\n" + details;
            appWindow.showOperationError(title, "", -1, -1, "");
        }

        function onErrorStringChanged() {
            if (D3UsbAccess.errorString.length > 0)
                appWindow.showOperationError(
                    D3UsbAccess.errorString, "", -1, -1, "");
        }
    }

    SettingsPopup {
        id: settingsPopup
        host: appWindow
    }
}
