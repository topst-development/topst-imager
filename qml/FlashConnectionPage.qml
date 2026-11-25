// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: recognitionPage
    required property var host
    clip: true
    property bool boardConnected: host.selectedDevice && host.deviceIsConnected(host.selectedDevice.device_id)

    ScrollView {
        id: d3BootScroll
        objectName: "d3BootScroll"
        visible: host.selectedDeviceIsD3G && host.flashSetupStep === host.d3BootModeStep
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        onVisibleChanged: {
            if (visible) {
                Qt.callLater(function () {
                    DeviceManager.refresh();
                });
            }
        }

        ColumnLayout {
            width: Math.max(0, Math.min(d3BootScroll.availableWidth - 16, 540))
            x: Math.max(8, (d3BootScroll.availableWidth - width) / 2)
            spacing: 8

            Rectangle {
                id: d3BootModeDemo
                objectName: "d3BootModeDemo"
                property int phase: 0
                visible: d3BootScroll.visible
                Layout.fillWidth: true
                Layout.preferredHeight: 82
                Layout.topMargin: 2
                radius: 7
                color: host.darkMode ? "#202B33" : "#F5F9FC"
                border.color: host.borderColor
                clip: true

                Image {
                    id: d3BootBoardCrop
                    x: 6
                    y: 6
                    width: 132
                    height: 70
                    source: "qrc:/images/topst_d3-g.png"
                    sourceClipRect: Qt.rect(1245, 1040, 302, 160)
                    fillMode: Image.Stretch
                    smooth: true
                    mipmap: true
                }

                BootModeMarker {
                    id: d3BootSwitchMarker
                    objectName: "d3BootSwitchMarker"
                    x: d3BootBoardCrop.x + d3BootBoardCrop.width * 0.285 - width / 2
                    y: d3BootBoardCrop.y + d3BootBoardCrop.height * 0.47 - height / 2
                    markerColor: host.activeColor
                    pulseActive: d3BootModeDemo.phase === 0
                                 || d3BootModeDemo.phase === 1
                                 || d3BootModeDemo.phase === 3
                }

                BootModeMarker {
                    id: d3ResetSwitchMarker
                    objectName: "d3ResetSwitchMarker"
                    x: d3BootBoardCrop.x + d3BootBoardCrop.width * 0.685 - width / 2
                    y: d3BootBoardCrop.y + d3BootBoardCrop.height * 0.703 - height / 2
                    markerColor: "#F59E0B"
                    pulseActive: d3BootModeDemo.phase === 2
                }

                Column {
                    anchors.left: d3BootBoardCrop.right
                    anchors.leftMargin: 12
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4
                    Text {
                        width: parent.width
                        text: host.t("firmwareMode")
                        color: host.titleColor
                        font.pixelSize: 13
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: [host.t("bootPress"), host.t("bootHold"), host.t("resetToggle"), host.t("bootRelease")][d3BootModeDemo.phase]
                        color: d3BootModeDemo.phase === 2 ? "#D97706" : (d3BootModeDemo.phase === 1 ? host.bootHoldColor : host.activeTextColor)
                        font.pixelSize: 12
                        font.bold: true
                        elide: Text.ElideRight
                    }
                }

                Timer {
                    interval: 2000
                    repeat: true
                    running: d3BootModeDemo.visible && host.currentStep === 3 && host.flashSetupStep === host.d3BootModeStep
                    onTriggered: d3BootModeDemo.phase = (d3BootModeDemo.phase + 1) % 4
                }
            }

            Text {
                text: host.t("bootInstruction")
                color: host.bodyColor
                font.pixelSize: 11
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                objectName: "d3RecognitionContent"
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(158, d3RecognitionLayout.implicitHeight + 20)
                Layout.minimumHeight: Layout.preferredHeight
                radius: 7
                color: host.darkMode ? "#202B33" : "#F5F9FC"
                border.color: host.borderColor
                border.width: 1

                ColumnLayout {
                    id: d3RecognitionLayout
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    Text {
                        text: host.t("boardDetection")
                        color: host.titleColor
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                    }

                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 8
                        Rectangle {
                            width: 12
                            height: 12
                            radius: 6
                            color: recognitionPage.boardConnected ? host.successColor : host.disconnectedColor
                        }
                        Text {
                            text: recognitionPage.boardConnected ? host.t("connected") : host.t("disconnected")
                            color: recognitionPage.boardConnected ? host.successColor : host.disconnectedColor
                            font.pixelSize: 15
                            font.bold: true
                        }
                    }

                    Text {
                        text: host.selectedDevice ? host.connectionGuideForDevice(host.selectedDevice.device_id) : ""
                        color: host.bodyColor
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                    }

                    ColumnLayout {
                        visible: D3UsbAccess.permissionSetupSupported
                            && recognitionPage.boardConnected
                            && !D3UsbAccess.selectedPortAccessible
                        Layout.fillWidth: true
                        spacing: 6

                        Text {
                            visible: D3UsbAccess.ports.length > 1
                            text: host.t("linuxD3SingleDevice")
                            color: host.dangerColor
                            font.pixelSize: 11
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            horizontalAlignment: Text.AlignHCenter
                        }

                        Text {
                            visible: D3UsbAccess.selectedPortNumber.length > 0
                            text: host.t("linuxPermissionRequired").replace(
                                "%1", D3UsbAccess.selectedPortNumber)
                            color: host.dangerColor
                            font.pixelSize: 11
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            horizontalAlignment: Text.AlignHCenter
                        }

                        Item {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34

                            SecondaryActionButton {
                                theme: host
                                objectName: "d3PermissionButton"
                                text: D3UsbAccess.permissionOperationBusy
                                    ? host.t("permissionConfiguring")
                                    : host.t("configurePermissions")
                                enabled: D3UsbAccess.selectedPortNumber.length > 0
                                    && !D3UsbAccess.permissionOperationBusy
                                anchors.horizontalCenter: parent.horizontalCenter
                                width: 170
                                height: 34
                                onClicked: D3UsbAccess.grantSelectedPortAccess()
                            }
                        }
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 8
                        SecondaryActionButton {
                            theme: host
                            objectName: "d3CheckAgainButton"
                            text: host.t("checkAgain")
                            Layout.preferredWidth: 110
                            Layout.preferredHeight: 34
                            onClicked: DeviceManager.refresh()
                        }
                        PrimaryActionButton {
                            theme: host
                            objectName: "d3FlashButton"
                            text: host.t("startFlash")
                            enabled: recognitionPage.boardConnected
                                && (!D3UsbAccess.permissionSetupSupported
                                    || (D3UsbAccess.selectedPortAccessible
                                        && !D3UsbAccess.permissionOperationBusy))
                            Layout.preferredWidth: 130
                            Layout.preferredHeight: 34
                            onClicked: host.beginFlashPipeline()
                        }
                    }
                }
            }

            Item {
                Layout.preferredHeight: 2
            }
        }
    }

    ColumnLayout {
        id: recognitionContent
        objectName: "recognitionContent"
        visible: !host.selectedDeviceIsAiG && !host.selectedDeviceIsVcpG && !host.selectedDeviceIsD3G
        anchors.centerIn: parent
        width: Math.min(parent.width, 500)
        spacing: 12

        Text {
            text: host.t("usbDriverStep2")
            color: host.titleColor
            font.pixelSize: 18
            font.bold: true
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8
            Rectangle {
                width: 12
                height: 12
                radius: 6
                color: recognitionPage.boardConnected ? host.successColor : host.disconnectedColor
            }
            Text {
                text: recognitionPage.boardConnected ? host.t("connected") : host.t("disconnected")
                color: recognitionPage.boardConnected ? host.successColor : host.disconnectedColor
                font.pixelSize: 16
                font.bold: true
            }
        }

        Text {
            text: host.selectedDevice ? host.connectionGuideForDevice(host.selectedDevice.device_id) : ""
            color: host.bodyColor
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8
            SecondaryActionButton {
                theme: host
                text: host.t("checkAgain")
                Layout.preferredWidth: 110
                Layout.preferredHeight: 40
                onClicked: {
                    DeviceManager.refresh();
                }
            }
            PrimaryActionButton {
                theme: host
                text: host.t("startFlash")
                enabled: recognitionPage.boardConnected
                Layout.preferredWidth: 130
                Layout.preferredHeight: 40
                onClicked: host.beginFlashPipeline()
            }
        }
    }

    ScrollView {
        id: vcpComScroll
        objectName: "vcpComScroll"
        visible: host.selectedDeviceIsVcpG
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        onVisibleChanged: {
            if (visible)
                Qt.callLater(function () { SerialPortManager.refresh(); });
        }

        ColumnLayout {
            width: Math.max(0, Math.min(vcpComScroll.availableWidth - 16, 540))
            x: Math.max(8, (vcpComScroll.availableWidth - width) / 2)
            spacing: 8

            Rectangle {
                id: vcpBootModeDemo
                objectName: "vcpBootModeDemo"
                property int phase: 0
                Layout.fillWidth: true
                Layout.preferredHeight: 82
                Layout.topMargin: 2
                radius: 7
                color: host.darkMode ? "#202B33" : "#F5F9FC"
                border.color: host.borderColor
                clip: true

                Image {
                    id: vcpBootBoardCrop
                    x: 6
                    y: 6
                    width: 82
                    height: 70
                    source: "qrc:/images/topst_vcp-g.png"
                    sourceClipRect: Qt.rect(1550, 700, 520, 610)
                    fillMode: Image.Stretch
                    smooth: true
                    mipmap: true
                }

                BootModeMarker {
                    id: vcpFwdnSwitchMarker
                    objectName: "vcpFwdnSwitchMarker"
                    x: vcpBootBoardCrop.x + vcpBootBoardCrop.width * 0.652 - width / 2
                    y: vcpBootBoardCrop.y + vcpBootBoardCrop.height * 0.257 - height / 2
                    markerColor: host.activeColor
                    pulseActive: vcpBootModeDemo.phase === 0
                                 || vcpBootModeDemo.phase === 1
                                 || vcpBootModeDemo.phase === 3
                }

                BootModeMarker {
                    id: vcpResetSwitchMarker
                    objectName: "vcpResetSwitchMarker"
                    x: vcpBootBoardCrop.x + vcpBootBoardCrop.width * 0.336 - width / 2
                    y: vcpBootBoardCrop.y + vcpBootBoardCrop.height * 0.675 - height / 2
                    markerColor: "#F59E0B"
                    pulseActive: vcpBootModeDemo.phase === 2
                }

                Column {
                    anchors.left: vcpBootBoardCrop.right
                    anchors.leftMargin: 12
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Text {
                        width: parent.width
                        text: host.t("firmwareMode")
                        color: host.titleColor
                        font.pixelSize: 13
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: [host.t("vcpPress"), host.t("vcpHold"), host.t("resetToggle"), host.t("vcpRelease")][vcpBootModeDemo.phase]
                        color: vcpBootModeDemo.phase === 2
                            ? "#D97706"
                            : (vcpBootModeDemo.phase === 1
                               ? host.bootHoldColor : host.activeTextColor)
                        font.pixelSize: 12
                        font.bold: true
                        elide: Text.ElideRight
                    }
                }

                Timer {
                    interval: 2000
                    repeat: true
                    running: vcpBootModeDemo.visible
                        && host.currentStep === 3
                        && host.flashSetupStep === 1
                    onTriggered: vcpBootModeDemo.phase = (vcpBootModeDemo.phase + 1) % 4
                }
            }

            Text {
                text: host.t("vcpInstruction")
                color: host.bodyColor
                font.pixelSize: 11
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                text: host.t("chooseVcpCom")
                color: host.titleColor
                font.pixelSize: 14
                font.bold: true
                Layout.fillWidth: true
                Layout.topMargin: 8
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                ComboBox {
                    id: vcpSerialPortBox
                    objectName: "vcpSerialPortBox"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredHeight: 34
                    model: SerialPortManager.ports
                    textRole: "label"
                    currentIndex: SerialPortManager.selectedPortPosition
                    enabled: !SerialPortManager.temporaryAccessActive
                        && !SerialPortManager.permissionOperationBusy
                    displayText: currentIndex >= 0 ? currentText : host.t("selectUsbCom")
                    contentItem: Text {
                        text: vcpSerialPortBox.displayText
                        color: host.titleColor
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    onActivated: function (index) {
                        SerialPortManager.selectPortAt(index);
                    }
                }

                SecondaryActionButton {
                    theme: host
                    text: host.t("refresh")
                    enabled: !SerialPortManager.permissionOperationBusy
                    Layout.preferredWidth: 88
                    Layout.preferredHeight: 34
                    onClicked: SerialPortManager.refresh()
                }
            }

            Text {
                visible: SerialPortManager.ports.length === 0
                text: host.t("noUsbCom")
                color: host.dangerColor
                font.pixelSize: 10
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                visible: SerialPortManager.ports.length > 1 && SerialPortManager.selectedPortPosition < 0
                text: host.t("selectVcpCom")
                color: host.mutedColor
                font.pixelSize: 10
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
            }

            ColumnLayout {
                visible: SerialPortManager.permissionSetupSupported
                    && !SerialPortManager.selectedPortAccessible
                Layout.fillWidth: true
                spacing: 6

                Text {
                    visible: SerialPortManager.selectedPortNumber.length > 0
                    text: host.t("linuxPermissionRequired").replace(
                        "%1", SerialPortManager.selectedPortNumber)
                    color: host.dangerColor
                    font.pixelSize: 11
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                }

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34

                    SecondaryActionButton {
                        theme: host
                        objectName: "vcpPermissionButton"
                        text: SerialPortManager.permissionOperationBusy
                            ? host.t("permissionConfiguring")
                            : host.t("configurePermissions")
                        enabled: SerialPortManager.selectedPortNumber.length > 0
                            && !SerialPortManager.permissionOperationBusy
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 170
                        height: 34
                        onClicked: SerialPortManager.grantSelectedPortAccess()
                    }
                }
            }

            PrimaryActionButton {
                theme: host
                objectName: "vcpComFlashButton"
                text: host.t("startFlash")
                visible: !SerialPortManager.permissionSetupSupported
                    || SerialPortManager.selectedPortAccessible
                enabled: SerialPortManager.selectedPortNumber.length > 0
                    && (!SerialPortManager.permissionSetupSupported
                        || SerialPortManager.selectedPortAccessible)
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 130
                Layout.preferredHeight: 34
                onClicked: host.beginFlashPipeline()
            }

            Item {
                Layout.preferredHeight: 2
            }
        }
    }

    ScrollView {
        id: aiBootScroll
        visible: host.selectedDeviceIsAiG
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: Math.max(0, Math.min(aiBootScroll.availableWidth - 16, 540))
            x: Math.max(8, (aiBootScroll.availableWidth - width) / 2)
            spacing: 4

            Rectangle {
                id: aiBootModeDemo
                objectName: "aiBootModeDemo"
                property int phase: 0
                visible: host.flashSetupStep === 2
                Layout.fillWidth: true
                Layout.preferredHeight: 82
                Layout.topMargin: 2
                radius: 7
                color: host.darkMode ? "#202B33" : "#F5F9FC"
                border.color: host.borderColor
                clip: true

                Image {
                    id: aiBootBoardCrop
                    x: 6
                    y: 6
                    width: 132
                    height: 70
                    source: "qrc:/images/topst_ai-g.png"
                    sourceClipRect: Qt.rect(1300, 1060, 302, 160)
                    fillMode: Image.Stretch
                    smooth: true
                    mipmap: true
                }

                BootModeMarker {
                    id: aiBootSwitchMarker
                    objectName: "aiBootSwitchMarker"
                    x: aiBootBoardCrop.x + aiBootBoardCrop.width * 0.318 - width / 2
                    y: aiBootBoardCrop.y + aiBootBoardCrop.height * 0.47 - height / 2
                    markerColor: host.activeColor
                    pulseActive: aiBootModeDemo.phase === 0
                                 || aiBootModeDemo.phase === 1
                                 || aiBootModeDemo.phase === 3
                }

                BootModeMarker {
                    id: aiResetSwitchMarker
                    objectName: "aiResetSwitchMarker"
                    x: aiBootBoardCrop.x + aiBootBoardCrop.width * 0.726 - width / 2
                    y: aiBootBoardCrop.y + aiBootBoardCrop.height * 0.703 - height / 2
                    markerColor: "#F59E0B"
                    pulseActive: aiBootModeDemo.phase === 2
                }

                Column {
                    anchors.left: aiBootBoardCrop.right
                    anchors.leftMargin: 12
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4
                    Text {
                        width: parent.width
                        text: host.t("firmwareMode")
                        color: host.titleColor
                        font.pixelSize: 13
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: [host.t("bootPress"), host.t("bootHold"), host.t("resetToggle"), host.t("bootRelease")][aiBootModeDemo.phase]
                        color: aiBootModeDemo.phase === 2 ? "#D97706" : (aiBootModeDemo.phase === 1 ? host.bootHoldColor : host.activeTextColor)
                        font.pixelSize: 12
                        font.bold: true
                        elide: Text.ElideRight
                    }
                }

                Timer {
                    interval: 2000
                    repeat: true
                    running: aiBootModeDemo.visible && host.currentStep === 3 && host.flashSetupStep === 2
                    onTriggered: aiBootModeDemo.phase = (aiBootModeDemo.phase + 1) % 4
                }
            }

            Text {
                text: host.t("bootInstruction")
                color: host.bodyColor
                font.pixelSize: 11
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 158
                radius: 7
                color: host.darkMode ? "#202B33" : "#F5F9FC"
                border.color: host.borderColor
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 7

                    Text {
                        text: host.t("chooseAiCom")
                        color: host.titleColor
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ComboBox {
                            id: aiSerialPortBox
                            objectName: "aiSerialPortBox"
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            Layout.preferredHeight: 34
                            model: SerialPortManager.ports
                            textRole: "label"
                            currentIndex: SerialPortManager.selectedPortPosition
                            enabled: !SerialPortManager.temporaryAccessActive
                                && !SerialPortManager.permissionOperationBusy
                            displayText: currentIndex >= 0 ? currentText : host.t("selectUsbCom")
                            contentItem: Text {
                                text: aiSerialPortBox.displayText
                                color: host.titleColor
                                font.pixelSize: 12
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                            }
                            onActivated: function (index) {
                                SerialPortManager.selectPortAt(index);
                            }
                        }
                        SecondaryActionButton {
                            theme: host
                            text: host.t("refresh")
                            enabled: !SerialPortManager.permissionOperationBusy
                            Layout.preferredWidth: 88
                            Layout.preferredHeight: 34
                            onClicked: SerialPortManager.refresh()
                        }
                    }

                    Text {
                        visible: SerialPortManager.ports.length === 0
                        text: host.t("noUsbCom")
                        color: host.dangerColor
                        font.pixelSize: 10
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Text {
                        visible: SerialPortManager.ports.length > 1 && SerialPortManager.selectedPortPosition < 0
                        text: host.t("selectAiCom")
                        color: host.mutedColor
                        font.pixelSize: 10
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                    }

                    PrimaryActionButton {
                        theme: host
                        objectName: "aiStepActionButton"
                        text: host.t("startFlash")
                        visible: host.simulatedAiGConnected
                            || !SerialPortManager.permissionSetupSupported
                            || SerialPortManager.selectedPortAccessible
                        enabled: host.simulatedAiGConnected
                            || (AiNetworkManager.networkConfigured
                                && SerialPortManager.selectedPortNumber.length > 0
                                && (!SerialPortManager.permissionSetupSupported
                                    || SerialPortManager.selectedPortAccessible))
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 130
                        Layout.preferredHeight: 34
                        onClicked: host.beginFlashPipeline()
                    }
                }
            }

            ColumnLayout {
                visible: SerialPortManager.permissionSetupSupported
                    && !SerialPortManager.selectedPortAccessible
                Layout.fillWidth: true
                spacing: 6

                Text {
                    visible: SerialPortManager.selectedPortNumber.length > 0
                    text: host.t("linuxPermissionRequired").replace(
                        "%1", SerialPortManager.selectedPortNumber)
                    color: host.dangerColor
                    font.pixelSize: 11
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                }

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34

                    SecondaryActionButton {
                        theme: host
                        objectName: "aiPermissionButton"
                        text: SerialPortManager.permissionOperationBusy
                            ? host.t("permissionConfiguring")
                            : host.t("configurePermissions")
                        enabled: SerialPortManager.selectedPortNumber.length > 0
                            && !SerialPortManager.permissionOperationBusy
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 170
                        height: 34
                        onClicked: SerialPortManager.grantSelectedPortAccess()
                    }
                }
            }

            Item {
                Layout.preferredHeight: 2
            }
        }
    }
}
