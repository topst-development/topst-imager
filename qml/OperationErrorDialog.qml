import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

Dialog {
    id: operationError
    required property var host
    anchors.centerIn: Overlay.overlay
    width: 430
    modal: true
    title: host.t("error")
    standardButtons: Dialog.NoButton
    property string message: ""
    property string retryMode: ""
    readonly property string localizedMessage: host.localizedBackendMessage(message)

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
            text: operationError.localizedMessage
            color: host.bodyColor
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
                theme: host
                text: host.t("back")
                Layout.preferredWidth: 120
                Layout.preferredHeight: 40
                onClicked: {
                    operationError.close();
                    host.goToMainStep(2);
                }
            }

            PrimaryActionButton {
                theme: host
                text: host.t("retry")
                visible: operationError.retryMode.length > 0
                Layout.preferredWidth: 120
                Layout.preferredHeight: 40
                onClicked: operationError.retryOperation()
            }
        }
    }
}
