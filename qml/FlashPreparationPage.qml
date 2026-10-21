import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    required property var host
    clip: true

    ColumnLayout {
        id: driverPreparationContent
        objectName: "driverPreparationContent"
        visible: !host.selectedDeviceIsAiG && !host.selectedDeviceIsVcpG && (!host.selectedDeviceIsD3G || host.d3DriverStepEnabled)
        anchors.centerIn: parent
        width: Math.min(parent.width, 480)
        spacing: 14

        Text {
            text: host.t("driverStep")
            color: host.titleColor
            font.pixelSize: 18
            font.bold: true
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            text: host.selectedDevice ? host.driverGuideForDevice(host.selectedDevice.device_id) : ""
            color: host.bodyColor
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            text: host.t("driverDonePrompt")
            color: host.mutedColor
            font.pixelSize: 12
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }
        SecondaryActionButton {
            theme: host
            text: DriverInstaller.busy ? host.t("driverInstalling") : host.t("installDriver")
            enabled: DriverInstaller.available && !DriverInstaller.busy
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 190
            Layout.preferredHeight: 40
            onClicked: DriverInstaller.installVtcDriver()
        }
        Text {
            visible: DriverInstaller.statusMessage.length > 0
            text: host.localizedBackendMessage(DriverInstaller.statusMessage)
            color: DriverInstaller.errorString.length > 0 ? host.dangerColor : host.mutedColor
            font.pixelSize: 11
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }
        PrimaryActionButton {
            id: driverInstallCompleteButton
            theme: host
            text: host.t("driverComplete")
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 190
            Layout.preferredHeight: 40
            onClicked: {
                host.goToFlashSetupStep(host.selectedDeviceIsD3G ? host.d3BootModeStep : 2);
                if (!host.selectedDeviceIsD3G) {
                    // Show step 2 before a potentially slow USB scan.
                    Qt.callLater(function () {
                        DeviceManager.refresh();
                    });
                }
            }
        }
    }

    Item {
        id: vcpBootPage
        objectName: "vcpBootPage"
        visible: host.selectedDeviceIsVcpG
        anchors.fill: parent
        clip: true

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: Math.max(8, (parent.width - 540) / 2)
            anchors.rightMargin: anchors.leftMargin
            spacing: 4

            Text {
                text: host.t("firmwareModeStep")
                color: host.titleColor
                font.pixelSize: 16
                font.bold: true
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                id: vcpBootModeDemo
                objectName: "vcpBootModeDemo"
                property int phase: 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 76
                Layout.preferredHeight: 90
                Layout.maximumHeight: 90
                radius: 7
                color: host.darkMode ? "#202B33" : "#F5F9FC"
                border.color: host.borderColor
                clip: true

                Image {
                    id: vcpBootBoardCrop
                    x: 5
                    y: 5
                    width: 82
                    height: parent.height - 10
                    source: "qrc:/images/topst_vcp-g.png"
                    sourceClipRect: Qt.rect(1550, 700, 520, 610)
                    fillMode: Image.Stretch
                    smooth: true
                    mipmap: true
                }

                Rectangle {
                    id: vcpFwdnSwitchMarker
                    objectName: "vcpFwdnSwitchMarker"
                    x: vcpBootBoardCrop.x + vcpBootBoardCrop.width * 0.652 - width / 2
                    y: vcpBootBoardCrop.y + vcpBootBoardCrop.height * 0.257 - height / 2
                    width: vcpBootModeDemo.phase <= 2 ? 22 : 17
                    height: width
                    radius: width / 2
                    color: "transparent"
                    border.width: 3
                    border.color: vcpBootModeDemo.phase === 1 || vcpBootModeDemo.phase === 2 ? host.bootHoldColor : (vcpBootModeDemo.phase <= 2 ? host.activeColor : "#80FFFFFF")
                    Behavior on width {
                        NumberAnimation {
                            duration: 140
                        }
                    }
                }

                Rectangle {
                    id: vcpResetSwitchMarker
                    objectName: "vcpResetSwitchMarker"
                    x: vcpBootBoardCrop.x + vcpBootBoardCrop.width * 0.336 - width / 2
                    y: vcpBootBoardCrop.y + vcpBootBoardCrop.height * 0.675 - height / 2
                    width: vcpBootModeDemo.phase === 2 ? 22 : 17
                    height: width
                    radius: width / 2
                    color: "transparent"
                    border.width: 3
                    border.color: vcpBootModeDemo.phase === 2 ? "#F59E0B" : "#80FFFFFF"
                    Behavior on width {
                        NumberAnimation {
                            duration: 140
                        }
                    }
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
                        color: vcpBootModeDemo.phase === 2 ? "#D97706" : (vcpBootModeDemo.phase === 1 ? host.bootHoldColor : host.activeTextColor)
                        font.pixelSize: 12
                        font.bold: true
                        elide: Text.ElideRight
                    }
                }

                Timer {
                    interval: 850
                    repeat: true
                    running: vcpBootModeDemo.visible && host.currentStep === 3 && host.flashSetupStep === 1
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

            PrimaryActionButton {
                theme: host
                objectName: "vcpBootNextButton"
                text: host.t("next")
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 130
                Layout.preferredHeight: 34
                onClicked: {
                    host.goToFlashSetupStep(2);
                    SerialPortManager.refresh();
                }
            }

            Item {
                Layout.preferredHeight: 2
            }
        }
    }

    ScrollView {
        id: aiNetworkScroll
        objectName: "aiNetworkScroll"
        visible: host.selectedDeviceIsAiG
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: Math.max(0, Math.min(aiNetworkScroll.availableWidth - 16, 540))
            x: Math.max(8, (aiNetworkScroll.availableWidth - width) / 2)
            spacing: 6

            Text {
                text: host.t("chooseEthernet")
                color: host.bodyColor
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                Layout.topMargin: 4
                horizontalAlignment: Text.AlignHCenter
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                ComboBox {
                    id: aiNetworkAdapterBox
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    model: AiNetworkManager.adapters
                    textRole: "label"
                    currentIndex: AiNetworkManager.selectedAdapterPosition
                    contentItem: Text {
                        text: aiNetworkAdapterBox.displayText
                        color: host.titleColor
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    onActivated: function (index) {
                        AiNetworkManager.selectAdapterAt(index);
                    }
                }
                SecondaryActionButton {
                    theme: host
                    text: host.t("refresh")
                    Layout.preferredWidth: 100
                    Layout.preferredHeight: 40
                    onClicked: AiNetworkManager.refresh()
                }
            }

            Text {
                visible: AiNetworkManager.adapters.length === 0
                text: host.t("noEthernet")
                color: host.dangerColor
                font.pixelSize: 11
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 64
                radius: 6
                color: host.darkMode ? "#202B33" : "#F5F9FC"
                border.color: host.borderColor

                GridLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    columns: 2
                    columnSpacing: 18
                    rowSpacing: 3
                    Text {
                        text: "PC"
                        color: host.mutedColor
                        font.pixelSize: 11
                    }
                    Text {
                        text: "192.168.0.8 / 255.255.255.0"
                        color: host.titleColor
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Text {
                        text: "AI-G"
                        color: host.mutedColor
                        font.pixelSize: 11
                    }
                    Text {
                        text: "192.168.0.100 : 8080"
                        color: host.titleColor
                        font.pixelSize: 12
                        font.bold: true
                    }
                }
            }

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 8
                Rectangle {
                    width: 12
                    height: 12
                    radius: 6
                    color: AiNetworkManager.networkConfigured || host.simulatedAiGConnected ? host.successColor : host.disconnectedColor
                }
                Text {
                    text: AiNetworkManager.networkConfigured || host.simulatedAiGConnected ? host.t("networkComplete") : host.t("networkRequired")
                    color: AiNetworkManager.networkConfigured || host.simulatedAiGConnected ? host.successColor : host.disconnectedColor
                    font.pixelSize: 14
                    font.bold: true
                }
            }

            PrimaryActionButton {
                theme: host
                objectName: "aiNetworkNextButton"
                visible: AiNetworkManager.networkConfigured || host.simulatedAiGConnected
                Layout.alignment: Qt.AlignHCenter
                text: host.t("next")
                Layout.preferredWidth: 110
                Layout.preferredHeight: 38
                onClicked: {
                    host.goToFlashSetupStep(2);
                    AiNetworkManager.refresh();
                }
            }

            Item {
                Layout.preferredHeight: 2
            }
        }
    }
}
