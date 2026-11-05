// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

Dialog {
    id: operationError
    objectName: "operationErrorDialog"
    required property var host
    anchors.centerIn: Overlay.overlay
    width: 430
    modal: true
    closePolicy: Popup.NoAutoClose
    title: host.t("error")
    standardButtons: Dialog.NoButton
    property string message: ""
    property string retryMode: ""
    property int countdownSeconds: 0
    property bool recoveryStepReached: false
    readonly property string localizedMessage: host.localizedBackendMessage(message)
    readonly property int structuredSeparatorIndex: localizedMessage.indexOf("\n\n")
    readonly property bool hasStructuredMessage: structuredSeparatorIndex >= 0
    readonly property string messageTitle: hasStructuredMessage
        ? localizedMessage.substring(0, structuredSeparatorIndex)
        : localizedMessage
    readonly property string messageDetails: hasStructuredMessage
        ? localizedMessage.substring(structuredSeparatorIndex + 2)
        : ""

    function retryOperation() {
        close();
        if (retryMode === "package") {
            host.goToMainStep(3);
            host.goToFlashSetupStep(host.selectedDeviceFlashStepCount);
            PackageManager.retryLastOperation();
        } else if (retryMode === "flash") {
            host.goToMainStep(3);
            host.goToFlashSetupStep(host.selectedDeviceFlashStepCount);
            host.tryStartPreparedFlash();
        }
    }

    function copyDetails() {
        let details = localizedMessage;
        if (AppSupport.logFilePath.length > 0)
            details += "\n\nLog: " + AppSupport.logFilePath;
        AppSupport.copyText(details);
    }

    background: Rectangle {
        color: host.cardColor
        radius: 8
        border.color: host.borderColor
        border.width: 1
    }

    contentItem: ColumnLayout {
        spacing: 14

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: "⚠"
            color: host.dangerColor
            font.pixelSize: 32
            font.bold: true
        }

        Text {
            Layout.fillWidth: true
            leftPadding: 16
            rightPadding: 16
            text: operationError.messageTitle
            color: host.bodyColor
            font.bold: operationError.hasStructuredMessage
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        Rectangle {
            objectName: "operationErrorChecklist"
            visible: operationError.hasStructuredMessage
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            implicitHeight: checklistText.implicitHeight + 24
            radius: 6
            color: host.darkMode ? "#1E1E1E" : "#F7F9FB"
            border.color: host.borderColor
            border.width: 1

            Text {
                id: checklistText
                anchors.fill: parent
                anchors.margins: 12
                text: operationError.messageDetails
                color: host.bodyColor
                font.pixelSize: 12
                lineHeight: 1.3
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
            }
        }

        Text {
            visible: operationError.countdownSeconds > 0
                     || operationError.recoveryStepReached
            Layout.fillWidth: true
            text: operationError.countdownSeconds > 0
                  ? host.t("recoveryCountdown").replace(
                        "%1", operationError.countdownSeconds)
                  : host.t("recoveryStepReached")
            color: host.activeColor
            font.pixelSize: 12
            font.bold: true
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            SecondaryActionButton {
                theme: host
                text: host.t("copyDetails")
                Layout.preferredWidth: 150
                Layout.preferredHeight: 38
                onClicked: operationError.copyDetails()
            }

            SecondaryActionButton {
                theme: host
                text: host.t("openLogFolder")
                Layout.preferredWidth: 150
                Layout.preferredHeight: 38
                onClicked: AppSupport.openLogFolder()
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            SecondaryActionButton {
                objectName: "operationErrorConfirmButton"
                theme: host
                text: host.t("confirm")
                enabled: operationError.countdownSeconds <= 0
                Layout.preferredWidth: 120
                Layout.preferredHeight: 40
                onClicked: operationError.close()
            }

            PrimaryActionButton {
                objectName: "operationErrorRetryButton"
                theme: host
                text: host.t("retry")
                visible: operationError.retryMode.length > 0
                enabled: operationError.countdownSeconds <= 0
                Layout.preferredWidth: 120
                Layout.preferredHeight: 40
                onClicked: operationError.retryOperation()
            }
        }
    }
}
