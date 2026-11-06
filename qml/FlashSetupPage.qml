// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: flashSetupPage
    required property var host
    color: host.cardColor
    radius: 10
    border.color: host.borderColor
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: host.selectedDeviceIsAiG ? [host.numberedStep(1, "ethernet"), host.numberedStep(2, "bootModeAndComPort"), host.numberedStep(3, "flash")] : (host.selectedDeviceIsD3G ? (host.d3DriverStepEnabled ? [host.numberedStep(1, "driverGuide"), host.numberedStep(2, "bootModeAndBoardDetection"), host.numberedStep(3, "flash")] : [host.numberedStep(1, "bootModeAndBoardDetection"), host.numberedStep(2, "flash")]) : (host.selectedDeviceIsVcpG ? [host.numberedStep(1, "bootModeAndComPort"), host.numberedStep(2, "flash")] : [host.numberedStep(1, "driverGuide"), host.numberedStep(2, "boardDetection"), host.numberedStep(3, "flash")]))

                Rectangle {
                    readonly property bool isCurrentStep: index + 1 === host.flashSetupStep
                    readonly property bool isCompletedStep: index + 1 < host.flashSetupStep

                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredHeight: 46
                    radius: 5
                    color: isCurrentStep ? host.accentColor : (isCompletedStep ? host.completedIndicatorColor : host.inactiveColor)
                    border.color: isCurrentStep ? (host.darkMode ? "#FFFFFF" : "#003C68") : "transparent"
                    border.width: isCurrentStep ? 2 : 0
                    opacity: isCurrentStep ? 1.0 : (isCompletedStep ? 0.82 : 0.62)
                    scale: isCurrentStep ? 1.035 : 1.0
                    z: isCurrentStep ? 1 : 0

                    Behavior on scale {
                        NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                    }

                    Behavior on opacity {
                        NumberAnimation { duration: 150 }
                    }

                    Text {
                        anchors.fill: parent
                        anchors.margins: 5
                        text: modelData
                        color: index + 1 <= host.flashSetupStep ? host.accentForegroundColor : host.inactiveNumberColor
                        font.pixelSize: parent.isCurrentStep ? 12 : 11
                        font.bold: parent.isCurrentStep
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                }
            }
        }

        StackLayout {
            id: flashStepStack
            currentIndex: (host.selectedDeviceIsVcpG
                           || (host.selectedDeviceIsD3G && !host.d3DriverStepEnabled))
                ? (host.flashSetupStep === 1 ? 1 : 2)
                : (host.flashSetupStep === 1 ? 0
                   : (host.flashSetupStep < host.selectedDeviceFlashStepCount ? 1 : 2))
            Layout.fillWidth: true
            Layout.fillHeight: true

            FlashPreparationPage {
                host: flashSetupPage.host
            }

            FlashConnectionPage {
                host: flashSetupPage.host
            }

            FlashProgressPage {
                host: flashSetupPage.host
            }
        }
    }
}
