// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    required property var host
    color: host.cardColor
    radius: 10
    border.color: host.borderColor
    border.width: 1

    ScrollView {
        id: osScroll
        anchors.fill: parent
        anchors.margins: 12
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        Column {
            id: osList
            width: osScroll.availableWidth
            spacing: 8

            Repeater {
                model: host.availableOperatingSystems

                Button {
                    id: osButton
                    HoverHandler {
                        enabled: parent.enabled
                        cursorShape: Qt.PointingHandCursor
                    }
                    property bool isSelected: host.selectedOSIndex === index
                    text: modelData.category_name
                    hoverEnabled: true
                    width: osList.width
                    height: 68
                    padding: 10

                    background: Rectangle {
                        radius: 6
                        color: osButton.isSelected ? (host.darkMode ? "#123B56" : "#DCEFFC") : (osButton.hovered ? (host.darkMode ? "#333337" : "#EEF7FD") : host.cardColor)
                        Behavior on color {
                            ColorAnimation {
                                duration: 120
                            }
                        }
                    }

                    contentItem: RowLayout {
                        spacing: 12

                        ColumnLayout {
                            spacing: 2
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0

                            Text {
                                text: osButton.text
                                color: host.titleColor
                                font.pixelSize: 15
                                font.bold: osButton.isSelected
                                Layout.fillWidth: true
                            }

                            Text {
                                text: host.localizedCatalogText(modelData.description)
                                color: host.mutedColor
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                                maximumLineCount: 2
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                            }
                        }

                        Text {
                            visible: osButton.isSelected
                            text: host.t("selected")
                            color: host.activeTextColor
                            font.pixelSize: 11
                        }
                    }

                    onClicked: {
                        host.clearCustomImage();
                        host.selectedOSIndex = index;
                        host.selectedVersionIndex = -1;
                    }
                    onDoubleClicked: {
                        host.clearCustomImage();
                        host.selectedOSIndex = index;
                        host.selectedVersionIndex = -1;
                        host.goToMainStep(2);
                    }
                }
            }

            Button {
                id: customImageButton
                property bool isSelected: host.customImageMode
                width: osList.width
                height: 72
                padding: 10
                hoverEnabled: true

                HoverHandler {
                    enabled: parent.enabled
                    cursorShape: Qt.PointingHandCursor
                }

                background: Rectangle {
                    radius: 6
                    color: customImageButton.isSelected ? (host.darkMode ? "#123B56" : "#DCEFFC") : (customImageButton.hovered ? (host.darkMode ? "#333337" : "#EEF7FD") : host.cardColor)
                    Behavior on color {
                        ColorAnimation {
                            duration: 120
                        }
                    }
                }

                contentItem: RowLayout {
                    spacing: 12

                    ColumnLayout {
                        spacing: 3
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0

                        Text {
                            text: host.t("useCustom")
                            color: host.titleColor
                            font.pixelSize: 15
                            font.bold: customImageButton.isSelected
                            Layout.fillWidth: true
                        }

                        Text {
                            text: host.customImageIsValid ? (host.customImageInfo.file_name || "") : (host.customImageUsesRom ? host.t("chooseCustomRom") : host.t("chooseCustomFai"))
                            color: host.mutedColor
                            font.pixelSize: 11
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                        }
                    }

                    Text {
                        visible: customImageButton.isSelected
                        text: host.t("selected")
                        color: host.activeTextColor
                        font.pixelSize: 11
                    }
                }

                onClicked: host.selectCustomImageMode()
                onDoubleClicked: host.openCustomImagePage()
            }

            Text {
                visible: host.availableOperatingSystems.length === 0
                width: osList.width
                topPadding: 24
                text: host.t("noOperatingSystems")
                color: host.mutedColor
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
    }
}
