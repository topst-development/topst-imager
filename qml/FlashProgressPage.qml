// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    required property var host
    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width, 500)
        spacing: 8

        Text {
            text: host.numberedStep(host.selectedDeviceFlashStepCount, "flash")
            color: host.titleColor
            font.pixelSize: 18
            font.bold: true
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            text: host.selectedDevice ? host.flashGuideForDevice(host.selectedDevice.device_id) : ""
            color: host.mutedColor
            font.pixelSize: 11
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            visible: !host.customFlashActive
            Layout.fillWidth: true
            Text {
                text: host.t("download")
                color: host.bodyColor
                Layout.fillWidth: true
            }
            Text {
                text: PackageManager.downloadProgress + "%"
                color: host.activeColor
            }
        }
        ProgressBar {
            visible: !host.customFlashActive
            Layout.fillWidth: true
            value: PackageManager.downloadProgress / 100.0
        }

        Text {
            visible: !host.customFlashActive
                     && PackageManager.downloadStats.length > 0
            text: PackageManager.downloadStats
            color: host.mutedColor
            font.pixelSize: 10
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        RowLayout {
            visible: !host.customFlashActive
            Layout.fillWidth: true
            Text {
                text: host.t("extract")
                color: host.bodyColor
                Layout.fillWidth: true
            }
            Text {
                text: PackageManager.extractionProgress + "%"
                color: host.activeColor
            }
        }
        ProgressBar {
            visible: !host.customFlashActive
            Layout.fillWidth: true
            value: PackageManager.extractionProgress / 100.0
        }

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: host.t("flash")
                color: host.bodyColor
                Layout.fillWidth: true
            }
            Text {
                objectName: "flashProgressText"
                text: Flasher.progress + "%"
                color: host.activeColor
            }
        }
        ProgressBar {
            id: flashProgressBar
            objectName: "flashProgressBar"
            Layout.fillWidth: true
            value: Flasher.progress / 100.0
        }

        Text {
            text: host.localizedBackendMessage(PackageManager.busy ? PackageManager.statusMessage : Flasher.statusMessage)
            color: host.completedTextColor
            font.pixelSize: 12
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
    }
}
