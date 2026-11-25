// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

Dialog {
    id: flashCancelWarning
    required property var host
    anchors.centerIn: Overlay.overlay
    width: 430
    modal: true
    title: host.t("cancelFlashTitle")
    standardButtons: Dialog.NoButton

    background: Rectangle {
        color: host.cardColor
        radius: 8
        border.color: host.borderColor
        border.width: 1
    }

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: "⚠"
            color: host.dangerColor
            font.pixelSize: 34
            font.bold: true
        }

        Text {
            Layout.fillWidth: true
            leftPadding: 16
            rightPadding: 16
            bottomPadding: 10
            text: host.t("cancelFlashQuestion")
            color: host.bodyColor
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            Layout.fillWidth: true
            leftPadding: 16
            rightPadding: 16
            text: host.t("cancelFlashWarning")
            color: host.dangerColor
            font.pixelSize: 11
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Button {
                text: host.t("keepGoing")
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                background: Rectangle {
                    color: parent.hovered ? host.inactiveColor : host.cardColor
                    radius: 5
                    border.color: host.borderColor
                    border.width: 1
                }
                contentItem: Text {
                    text: parent.text
                    color: host.titleColor
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: flashCancelWarning.reject()
            }

            Button {
                text: host.t("cancelFlash")
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                background: Rectangle {
                    color: parent.hovered ? "#D13438" : host.dangerColor
                    radius: 5
                }
                contentItem: Text {
                    text: parent.text
                    color: "#FFFFFF"
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: flashCancelWarning.accept()
            }
        }
    }

    onAccepted: {
        PackageManager.cancel();
        Flasher.cancelFlashing();
        SerialPortManager.releaseTemporaryAccess();
        D3UsbAccess.releaseTemporaryAccess();
        host.preparedDeviceId = "";
        host.preparedWorkDirectory = "";
        host.preparedImageFileName = "";
        host.goToFlashSetupStep(host.selectedDeviceIsD3G ? host.d3BootModeStep : (host.selectedDeviceIsAiG ? 2 : (host.selectedDeviceIsVcpG ? 1 : 2)));
    }
}
