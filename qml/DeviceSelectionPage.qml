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
        id: deviceScroll
        anchors.fill: parent
        anchors.margins: 12
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        Column {
            id: deviceList
            width: deviceScroll.availableWidth
            spacing: 8

            Repeater {
                model: host.devices
                Button {
                    id: boardButton
                    HoverHandler {
                        enabled: parent.enabled
                        cursorShape: Qt.PointingHandCursor
                    }
                    property bool isSelected: host.selectedDeviceIndex === index
                    text: modelData.device_name
                    hoverEnabled: true
                    width: deviceList.width
                    height: 84
                    padding: 8

                    background: Rectangle {
                        radius: 6
                        color: boardButton.isSelected ? (host.darkMode ? "#123B56" : "#DCEFFC") : (boardButton.hovered ? (host.darkMode ? "#333337" : "#EEF7FD") : host.cardColor)
                        Behavior on color {
                            ColorAnimation {
                                duration: 120
                            }
                        }
                    }

                    contentItem: RowLayout {
                        spacing: 12

                        Item {
                            Layout.preferredWidth: 82
                            Layout.preferredHeight: 52
                            Image {
                                id: boardImage
                                anchors.fill: parent
                                source: host.catalogImageUrl(modelData.icon_url)
                                fillMode: Image.PreserveAspectFit
                                sourceSize: Qt.size(164, 104)
                                cache: false
                                asynchronous: true
                            }
                            Text {
                                anchors.centerIn: parent
                                width: parent.width
                                visible: boardImage.status === Image.Error
                                text: host.t("photoPending")
                                color: host.mutedColor
                                font.pixelSize: 11
                                horizontalAlignment: Text.AlignHCenter
                            }
                        }

                        ColumnLayout {
                            spacing: 2
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0

                            Text {
                                text: boardButton.text
                                color: host.titleColor
                                font.pixelSize: 15
                                font.bold: boardButton.isSelected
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
                            visible: boardButton.isSelected
                            text: host.t("selected")
                            color: host.activeColor
                            font.pixelSize: 11
                        }
                    }

                    onClicked: {
                        host.selectedDeviceIndex = index;
                        host.selectedOSIndex = -1;
                        host.selectedVersionIndex = -1;
                        host.clearCustomImage();
                    }
                    onDoubleClicked: {
                        host.selectedDeviceIndex = index;
                        host.selectedOSIndex = -1;
                        host.selectedVersionIndex = -1;
                        host.clearCustomImage();
                        host.goToMainStep(1);
                    }
                }
            }
        }
    }
}
