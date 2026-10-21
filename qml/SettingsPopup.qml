import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Popup {
    id: settingsPopup
    required property var host
    objectName: "settingsPopup"
    property bool pendingDarkMode: host.darkMode
    property string pendingLanguage: host.uiLanguage
    readonly property string koreanLanguageLabel: host.t("korean")
    readonly property string englishLanguageLabel: host.t("english")
    readonly property string japaneseLanguageLabel: host.t("japanese")
    readonly property string chineseLanguageLabel: host.t("chinese")
    readonly property string taiwaneseLanguageLabel: host.t("taiwanese")
    readonly property var themeOptions: [
        { value: "light", label: host.t("lightTheme") },
        { value: "dark", label: host.t("darkTheme") }
    ]
    readonly property var languageOptions: [
        { value: "ko", label: host.t("korean") },
        { value: "en", label: host.t("english") },
        { value: "ja", label: host.t("japanese") },
        { value: "zh", label: host.t("chinese") },
        { value: "tw", label: host.t("taiwanese") }
    ]
    function languageIndex(languageCode) {
        for (let index = 0; index < languageOptions.length; ++index) {
            if (languageOptions[index].value === languageCode)
                return index;
        }
        return 0;
    }
    function discardChanges() {
        close();
    }
    function saveChanges() {
        host.darkMode = pendingDarkMode;
        host.uiLanguage = pendingLanguage;
        close();
    }
    anchors.centerIn: Overlay.overlay
    width: 360
    height: 330
    padding: 16
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onAboutToShow: {
        pendingDarkMode = host.darkMode;
        pendingLanguage = host.uiLanguage;
    }

    background: Rectangle {
        color: host.cardColor
        border.color: host.borderColor
        radius: 8
    }

    contentItem: ColumnLayout {
        spacing: 10

        Text {
            text: host.t("options")
            color: host.titleColor
            font.pixelSize: 18
            font.bold: true
        }

        Text {
            text: host.t("theme")
            color: host.bodyColor
            font.pixelSize: 13
            Layout.topMargin: 4
        }

        SettingsSelectBox {
            id: themeSelectBox
            objectName: "settingsThemeSelectBox"
            theme: host
            model: settingsPopup.themeOptions
            currentIndex: settingsPopup.pendingDarkMode ? 1 : 0
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            onActivated: function (index) {
                settingsPopup.pendingDarkMode = index === 1;
            }
        }

        Text {
            text: host.t("language")
            color: host.bodyColor
            font.pixelSize: 13
            Layout.topMargin: 6
        }

        SettingsSelectBox {
            id: languageSelectBox
            objectName: "settingsLanguageSelectBox"
            theme: host
            model: settingsPopup.languageOptions
            currentIndex: settingsPopup.languageIndex(settingsPopup.pendingLanguage)
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            onActivated: function (index) {
                settingsPopup.pendingLanguage = settingsPopup.languageOptions[index].value;
            }
        }

        Item {
            Layout.fillHeight: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            SecondaryActionButton {
                theme: host
                objectName: "settingsCancelButton"
                text: host.t("cancel")
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                onClicked: settingsPopup.discardChanges()
            }

            PrimaryActionButton {
                theme: host
                objectName: "settingsSaveButton"
                text: host.t("save")
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                onClicked: {
                    settingsPopup.saveChanges();
                }
            }
        }
    }
}
