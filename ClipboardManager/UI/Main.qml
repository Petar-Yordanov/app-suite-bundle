import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "qrc:/SharedUI/theme" as Theme
import "qrc:/SharedUI/controls" as UI

ApplicationWindow {
    id: root
    width: 570
    height: 650
    minimumWidth: 410
    minimumHeight: 450
    title: "ClipDeck"
    visible: true
    property bool dark: controller.preferences.theme === "dark" ||
                        (controller.preferences.theme === "system" && Application.styleHints.colorScheme === Qt.Dark)
    // Findex theme (SharedUI) follows the ClipDeck theme preference.
    Binding { target: Theme.AppTheme; property: "mode"; value: root.dark ? "Dark" : "Light" }
    color: Theme.AppTheme.bg
    palette.window: color
    palette.windowText: Theme.AppTheme.text
    palette.base: Theme.AppTheme.surface3
    palette.alternateBase: Theme.AppTheme.borderSoft
    palette.text: palette.windowText
    palette.button: Theme.AppTheme.surface
    palette.buttonText: palette.windowText
    palette.highlight: Theme.AppTheme.accent
    palette.highlightedText: "#ffffff"
    palette.placeholderText: Theme.AppTheme.muted
    onClosing: function(close) { close.accepted = false; controller.hideUi() }
    Shortcut { sequence: "Escape"; onActivated: controller.hideUi() }

    header: ColumnLayout {
        spacing: 0
        Rectangle {
            Layout.fillWidth: true
            height: 70
            color: root.palette.base
            RowLayout {
                anchors.fill: parent; anchors.margins: 16
                ColumnLayout {
                    spacing: 3
                    Label { text: "ClipDeck"; font.pixelSize: 22; font.bold: true }
                    Label { text: "Local clipboard history"; font.pixelSize: 12; opacity: 0.7 }
                }
                Item { Layout.fillWidth: true }
                UI.ToolButton {
                    text: controller.paused ? "Resume" : "Pause"
                    onClicked: controller.paused = !controller.paused
                }
                UI.ToolButton { text: "Hide"; onClicked: controller.hideUi() }
            }
        }
        UI.TabBar {
            id: tabs
            Layout.fillWidth: true
            UI.TabButton { text: "History" }
            UI.TabButton { text: "Settings" }
        }
    }
    StackLayout {
        anchors.fill: parent
        currentIndex: tabs.currentIndex
        ColumnLayout {
            spacing: 9
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.topMargin: 14
                UI.TextField {
                    id: search
                    placeholderText: "Search clipboard history"
                    Layout.fillWidth: true
                    selectByMouse: true
                    onTextChanged: controller.search(text)
                    Accessible.name: "Search history"
                }
                UI.Button { text: "Clear"; onClicked: confirmClear.open() }
            }
            Label {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.fillWidth: true
                text: controller.storageSummary
                opacity: 0.75
                font.pixelSize: 12
            }
            ListView {
                id: history
                Layout.fillWidth: true; Layout.fillHeight: true
                Layout.leftMargin: 12; Layout.rightMargin: 12
                clip: true
                spacing: 6
                boundsBehavior: Flickable.StopAtBounds
                model: controller.entries
                ScrollBar.vertical: UI.ScrollBar { }
                delegate: Rectangle {
                    required property var modelData
                    width: history.width - 10
                    height: 91
                    radius: 8
                    color: root.palette.base
                    border.width: 1
                    border.color: Theme.AppTheme.border
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 12
                        spacing: 8
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 5
                            Label {
                                Layout.fillWidth: true
                                text: modelData.kind + "  ·  " + modelData.size
                                font.pixelSize: 11; font.bold: true
                                color: root.palette.highlight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.preview
                                textFormat: Text.PlainText
                                maximumLineCount: 2
                                wrapMode: Text.WrapAnywhere
                                elide: Text.ElideRight
                                font.pixelSize: 14
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.date
                                font.pixelSize: 11; opacity: 0.65
                                elide: Text.ElideRight
                            }
                        }
                        UI.Button {
                            text: "Copy"
                            onClicked: controller.restore(modelData.id)
                            Accessible.name: "Restore clipboard entry"
                        }
                        UI.ToolButton {
                            text: "×"
                            font.pixelSize: 20
                            onClicked: controller.remove(modelData.id)
                            Accessible.name: "Delete history entry"
                        }
                    }
                }
                Label {
                    anchors.centerIn: parent
                    visible: history.count === 0
                    text: search.text.length ? "No matching entries" : "Copy something to begin"
                    opacity: 0.65
                }
            }
        }
        UI.ScrollView {
            id: settingsView
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: settingsView.availableWidth
                spacing: 12
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.margins: 16
                    spacing: 10
                    Label { text: "History"; font.bold: true; font.pixelSize: 18 }
                    RowLayout {
                        Label { text: "Maximum entries"; Layout.fillWidth: true }
                        UI.SpinBox { id: maxCount; from: 1; to: 10000; editable: true; value: Number(controller.preferences.maxEntries) }
                    }
                    RowLayout {
                        Label { text: "Maximum storage (MiB)"; Layout.fillWidth: true }
                        UI.SpinBox { id: maxSize; from: 1; to: 8192; editable: true; value: Number(controller.preferences.maxMiB) }
                    }
                    UI.CheckBox { id: persist; text: "Keep history between launches"; checked: controller.preferences.persistent }
                    Label {
                        Layout.fillWidth: true
                        text: "When disabled, snapshots are kept only for this running session and removed when the app exits or next starts."
                        wrapMode: Text.WordWrap
                        font.pixelSize: 12; opacity: 0.75
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: root.palette.alternateBase }
                    Label { text: "Appearance and access"; font.bold: true; font.pixelSize: 18 }
                    RowLayout {
                        Label { text: "Theme"; Layout.fillWidth: true }
                        UI.ComboBox {
                            id: theme
                            model: ["system", "light", "dark"]
                            currentIndex: Math.max(0, model.indexOf(controller.preferences.theme))
                        }
                    }
                    RowLayout {
                        Label { text: "Global shortcut"; Layout.fillWidth: true }
                        UI.TextField { id: shortcut; text: controller.preferences.shortcut; placeholderText: "Ctrl+Shift+V"; Layout.preferredWidth: 170 }
                    }
                    UI.CheckBox { id: startup; text: "Start automatically at login"; checked: controller.preferences.autostart }
                    Label {
                        text: controller.limitations
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                        font.pixelSize: 12; opacity: 0.75
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: root.palette.alternateBase }
                    Label { text: "Updates"; font.bold: true; font.pixelSize: 18 }
                    UI.TextField {
                        id: feed
                        Layout.fillWidth: true
                        text: controller.preferences.updateFeed
                        placeholderText: "Trusted HTTPS release manifest (optional)"
                    }
                    Label {
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                        text: controller.updater.status; font.pixelSize: 12
                    }
                    RowLayout {
                        UI.Button { text: "Check now"; onClicked: controller.updater.check() }
                        UI.Button { text: "Open update"; enabled: controller.updater.ready; onClicked: controller.updater.install() }
                    }
                    UI.Button {
                        text: controller.settingsBusy ? "Saving…" : "Save settings"
                        enabled: !controller.settingsBusy
                        Layout.fillWidth: true
                        onClicked: controller.applySettings(maxCount.value, maxSize.value, persist.checked, theme.currentText,
                            shortcut.text, startup.checked, feed.text)
                    }
                    UI.Button { text: "Quit ClipDeck"; Layout.fillWidth: true; onClicked: controller.quit() }
                }
            }
        }
    }
    footer: Rectangle {
        height: 40; color: root.palette.base
        Label {
            anchors.fill: parent; anchors.margins: 10
            text: controller.status
            textFormat: Text.PlainText
            elide: Text.ElideRight; font.pixelSize: 12
        }
    }
    UI.Dialog {
        id: confirmClear
        anchors.centerIn: parent
        title: "Clear history?"
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        Label { text: "All stored clipboard items will be deleted.\nAn active file snapshot is kept until replaced."; wrapMode: Text.WordWrap }
        onAccepted: controller.clear()
    }
}
