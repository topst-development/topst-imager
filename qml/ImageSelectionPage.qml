// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: imageSelectionPage
    required property var host
    signal writeRequested
    color: host.cardColor
    radius: 10
    border.color: host.borderColor
    border.width: 1

    ScrollView {
        id: versionScroll
        anchors.fill: parent
        visible: !host.customImageMode
        anchors.margins: 12
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        Column {
            id: versionList
            width: versionScroll.availableWidth
            spacing: 8

            Repeater {
                model: host.availableVersions

                Button {
                    id: versionButton
                    HoverHandler {
                        enabled: parent.enabled
                        cursorShape: Qt.PointingHandCursor
                    }
                    property bool isSelected: host.selectedVersionIndex === index
                    property bool hasSizeInfo: (modelData.download_size || 0) > 0
                    property bool hasReleaseDate: (modelData.release_date || "").length > 0
                    text: modelData.version || modelData.name
                    hoverEnabled: true
                    width: versionList.width
                    height: 68 + (versionButton.hasSizeInfo ? 18 : 0) + (versionButton.hasReleaseDate ? 18 : 0)
                    padding: 10

                    background: Rectangle {
                        radius: 6
                        color: versionButton.isSelected ? (host.darkMode ? "#123B56" : "#DCEFFC") : (versionButton.hovered ? (host.darkMode ? "#333337" : "#EEF7FD") : host.cardColor)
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
                                text: versionButton.text
                                color: host.titleColor
                                font.pixelSize: 15
                                font.bold: versionButton.isSelected
                                Layout.fillWidth: true
                            }

                            Text {
                                text: host.localizedCatalogText(modelData.description)
                                color: host.mutedColor
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                                maximumLineCount: (versionButton.hasSizeInfo || versionButton.hasReleaseDate) ? 1 : 2
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                            }

                            Text {
                                visible: versionButton.hasSizeInfo
                                text: host.t("onlineDownload") + OsCatalog.formatBytes(modelData.download_size) + host.t("minimum") + OsCatalog.formatBytes(modelData.extract_size) + host.t("spaceRequired")
                                color: host.mutedColor
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                            }
                            Text {
                                visible: versionButton.hasReleaseDate
                                text: host.t("release") + (modelData.release_date || "")
                                color: host.mutedColor
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                            }

                        }

                        Text {
                            visible: versionButton.isSelected
                            text: host.t("selected")
                            color: host.activeTextColor
                            font.pixelSize: 11
                        }
                    }

                    onClicked: host.selectedVersionIndex = index
                    onDoubleClicked: {
                        host.selectedVersionIndex = index;
                        imageSelectionPage.writeRequested();
                    }
                }
            }

            Text {
                visible: host.availableVersions.length === 0
                width: versionList.width
                topPadding: 24
                text: host.t("noVersions")
                color: host.mutedColor
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
    }

    Item {
        anchors.fill: parent
        anchors.margins: 24
        visible: host.customImageMode

        ColumnLayout {
            anchors.fill: parent
            spacing: 12

            Text {
                text: host.customImageUsesRom ? host.t("customRom") : host.t("customFai")
                color: host.titleColor
                font.pixelSize: 18
                font.bold: true
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                text: host.customImageUsesRom ? host.t("dropRom") : host.t("dropFai")
                color: host.mutedColor
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                id: customDropPanel
                enabled: host.currentStep === 2 && host.customImageMode && !Flasher.busy && !PackageManager.busy
                Layout.fillWidth: true
                Layout.preferredHeight: 180
                Layout.minimumHeight: 170
                Layout.maximumHeight: 190
                Layout.alignment: Qt.AlignTop
                radius: 8
                color: customDropArea.containsDrag ? (host.darkMode ? "#123B56" : "#E8F5FD") : host.cardColor
                border.color: customDropArea.containsDrag ? host.activeColor : (host.customImageIsValid ? host.completedTextColor : host.borderColor)
                border.width: customDropArea.containsDrag ? 2 : 1

                Behavior on color {
                    ColorAnimation {
                        duration: 120
                    }
                }

                DropArea {
                    id: customDropArea
                    anchors.fill: parent

                    onEntered: function (drag) {
                        if (drag.hasUrls && drag.urls.length === 1)
                            drag.accept(Qt.CopyAction);
                        else
                            drag.accepted = false;
                    }
                    onPositionChanged: function (drag) {
                        if (drag.hasUrls && drag.urls.length === 1)
                            drag.accept(Qt.CopyAction);
                        else
                            drag.accepted = false;
                    }
                    onDropped: function (drop) {
                        if (!drop.hasUrls || drop.urls.length !== 1) {
                            drop.accepted = false;
                            return;
                        }
                        host.applyCustomImage(drop.urls[0]);
                        drop.accept(Qt.CopyAction);
                    }
                }

                ColumnLayout {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 40, 430)
                    spacing: 8

                    Text {
                        text: host.customImageIsValid ? "✓" : "⇩"
                        color: host.customImageIsValid ? host.completedTextColor : host.activeColor
                        font.pixelSize: 34
                        font.bold: true
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Text {
                        text: host.customImageIsValid ? host.customImageInfo.file_name : host.t("dropHere")
                        color: host.titleColor
                        font.pixelSize: 15
                        font.bold: true
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Text {
                        visible: host.customImageIsValid
                        text: host.customImageIsValid ? host.customImageInfo.file_path : ""
                        color: host.mutedColor
                        font.pixelSize: 10
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Text {
                        visible: host.customImageIsValid
                        text: host.customImageIsValid ? host.t("fileSize") + OsCatalog.formatBytes(host.customImageInfo.file_size) : ""
                        color: host.mutedColor
                        font.pixelSize: 11
                        Layout.alignment: Qt.AlignHCenter
                    }

                    PrimaryActionButton {
                        theme: host
                        text: host.customImageUsesRom ? host.t("findRom") : host.t("findFai")
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 170
                        Layout.preferredHeight: 40
                        onClicked: host.openCustomImageDialog()
                    }
                }
            }

            Item {
                Layout.fillHeight: true
                Layout.minimumHeight: 8
            }
        }
    }
}
