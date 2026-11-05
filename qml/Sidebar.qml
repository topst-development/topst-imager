// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    required property var host
    signal openSettingsRequested
    objectName: "sidebarPanel"
    Layout.preferredWidth: 280
    Layout.minimumWidth: 280
    Layout.maximumWidth: 280
    Layout.fillHeight: true
    color: host.sidebarColor
    border.color: host.borderColor
    border.width: 1
    clip: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 20

        // 로고 및 타이틀
        Text {
            text: host.t("setupSteps")
            color: host.brandColor
            font.pixelSize: 24
            font.bold: true
            font.letterSpacing: 1
            lineHeight: 1.0
            Layout.bottomMargin: 10
        }

        // 단계 리스트 생성
        Repeater {
            model: host.stepNames
            RowLayout {
                objectName: "setupStepRow_" + index
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.minimumHeight: 30
                spacing: 12

                property bool isCompleted: index < host.currentStep
                property bool isCurrent: index === host.currentStep

                // 원형 인디케이터 번호
                Rectangle {
                    Layout.preferredWidth: 30
                    Layout.minimumWidth: 30
                    Layout.maximumWidth: 30
                    Layout.preferredHeight: 30
                    Layout.minimumHeight: 30
                    Layout.maximumHeight: 30
                    radius: 15
                    // Current, completed, and pending step indicators
                    color: isCurrent ? host.accentColor : (isCompleted ? host.completedIndicatorColor : host.inactiveColor)

                    Text {
                        anchors.centerIn: parent
                        text: isCompleted ? "✓" : (index + 1)
                        color: (isCurrent || isCompleted) ? host.accentForegroundColor : host.inactiveNumberColor
                        font.bold: true
                        font.pixelSize: 14
                    }
                }

                // 단계 이름 텍스트
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.alignment: Qt.AlignVCenter
                    text: modelData
                    // 텍스트 색상도 상태에 따라 변경
                    color: isCurrent ? host.activeTextColor : (isCompleted ? host.completedTextColor : host.mutedColor)
                    font.pixelSize: 15
                    font.bold: isCurrent
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                }
            }
        }

        Item {
            Layout.fillHeight: true
        } // 빈 공간 밀어내기

        Button {
            id: settingsButton
            objectName: "settingsButton"
            hoverEnabled: true
            HoverHandler {
                enabled: parent.enabled
                cursorShape: Qt.PointingHandCursor
            }
            text: host.t("options")
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.maximumWidth: parent.width
            Layout.preferredHeight: 30
            implicitWidth: 0
            background: Rectangle {
                color: settingsButton.down
                    ? host.inactiveColor
                    : (settingsButton.hovered
                       ? (host.darkMode ? "#333337" : "#F3F3F3")
                       : host.cardColor)
                border.color: settingsButton.hovered
                    ? host.activeColor : host.borderColor
                border.width: 1
                radius: 5
                Behavior on color {
                    ColorAnimation { duration: 120 }
                }
                Behavior on border.color {
                    ColorAnimation { duration: 120 }
                }
            }
            contentItem: Text {
                text: parent.text
                color: settingsButton.hovered
                    ? host.activeColor : host.titleColor
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            onClicked: openSettingsRequested()
        }
    }
}
