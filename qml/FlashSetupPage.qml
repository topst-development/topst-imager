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
                model: host.selectedDeviceIsAiG ? [host.numberedStep(1, "ethernet"), host.numberedStep(2, "bootMode"), host.numberedStep(3, "comPort"), host.numberedStep(4, "flash")] : (host.selectedDeviceIsD3G ? (host.d3DriverStepEnabled ? [host.numberedStep(1, "driverGuide"), host.numberedStep(2, "bootMode"), host.numberedStep(3, "boardDetection"), host.numberedStep(4, "flash")] : [host.numberedStep(1, "bootMode"), host.numberedStep(2, "boardDetection"), host.numberedStep(3, "flash")]) : (host.selectedDeviceIsVcpG ? [host.numberedStep(1, "bootMode"), host.numberedStep(2, "comPort"), host.numberedStep(3, "flash")] : [host.numberedStep(1, "driverGuide"), host.numberedStep(2, "boardDetection"), host.numberedStep(3, "flash")]))

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34
                    radius: 5
                    color: index + 1 === host.flashSetupStep ? host.accentColor : (index + 1 < host.flashSetupStep ? host.completedIndicatorColor : host.inactiveColor)

                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        color: index + 1 <= host.flashSetupStep ? host.accentForegroundColor : host.inactiveNumberColor
                        font.pixelSize: host.selectedDeviceUsesFourFlashSteps ? 11 : 12
                        font.bold: index + 1 === host.flashSetupStep
                    }
                }
            }
        }

        StackLayout {
            id: flashStepStack
            currentIndex: host.selectedDeviceIsD3G && !host.d3DriverStepEnabled ? (host.flashSetupStep <= host.d3DetectionStep ? 1 : 2) : (host.selectedDeviceUsesFourFlashSteps ? (host.flashSetupStep === 1 ? 0 : (host.flashSetupStep <= 3 ? 1 : 2)) : host.flashSetupStep - 1)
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
