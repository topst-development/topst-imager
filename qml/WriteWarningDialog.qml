// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

Dialog {
    id: writeWarning
    required property var host
    anchors.centerIn: Overlay.overlay
    width: 430
    modal: true
    title: host.t("writeConfirm")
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
            textFormat: Text.RichText
            text: host.t("erasePrefix") + "<b><font color='" + host.dangerColor + "'>" + host.t("deleted") + "</font></b>" + host.t("continueQuestion")
            color: host.bodyColor
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Button {
                text: host.t("cancel")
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
                onClicked: writeWarning.reject()
            }

            Button {
                text: host.t("confirm")
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                background: Rectangle {
                    color: parent.hovered ? "#2294E8" : host.accentColor
                    radius: 5
                }
                contentItem: Text {
                    text: parent.text
                    color: host.accentForegroundColor
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: writeWarning.accept()
            }
        }
    }

    onAccepted: {
        if (!host.selectedDevice || !host.selectedVersion)
            return;
        host.goToMainStep(3);
        host.goToFlashSetupStep(1);
        if (host.selectedDeviceIsAiG) {
            AiNetworkManager.refresh();
        }
        host.preparedDeviceId = "";
        host.preparedWorkDirectory = "";
        host.preparedImageFileName = "";
    }
}
