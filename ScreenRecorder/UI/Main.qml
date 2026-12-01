import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "qrc:/SharedUI/theme" as Theme
import "qrc:/SharedUI/controls" as UI

ApplicationWindow {
    id: root
    width: 640
    height: 740
    minimumWidth: 510
    minimumHeight: 400
    visible: false
    title: "Screen Recorder"
    // Findex theme (SharedUI) follows the recorder theme preference.
    Binding { target: Theme.AppTheme; property: "mode"; value: recorder.dark ? "Dark" : "Light" }
    color: Theme.AppTheme.bg
    readonly property color fg: Theme.AppTheme.text
    readonly property color muted: Theme.AppTheme.muted
    readonly property color surface: Theme.AppTheme.surface3
    readonly property bool idle: recorder.state === 0
    readonly property bool paused: recorder.state === 4
    readonly property bool recording: recorder.state === 2
    palette.window: root.color
    palette.windowText: fg
    palette.text: fg
    palette.base: surface
    palette.button: surface
    palette.buttonText: fg
    palette.highlight: Theme.AppTheme.accent
    palette.placeholderText: Theme.AppTheme.muted
    palette.highlightedText: "#ffffff"
    onClosing: function(close) { close.accepted = false; recorder.closeUi() }

    FolderDialog {
        id: folder
        title: "Choose recordings folder"
        onAccepted: recorder.setOutputUrl(selectedFolder)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            Rectangle {
                width: 15; height: 15; radius: 7.5
                color: root.idle ? "#7e8c9e" : root.paused ? "#d3a650" : "#de4848"
            }
            Label { text: root.idle ? "Screen recorder" : root.paused ? "Paused" : "Recording"; font.pixelSize: 21; font.weight: Font.DemiBold; color: root.fg }
            Item { Layout.fillWidth: true }
            Label { text: recorder.duration; font.pixelSize: 21; font.family: "monospace"; color: root.fg }
        }

        UI.ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: scroll.availableWidth
                spacing: 12
                UI.GroupBox {
                    title: "Capture"
                    Layout.fillWidth: true
                    enabled: root.idle
                    ColumnLayout {
                        anchors.fill: parent
                        RowLayout {
                            Layout.fillWidth: true
                            UI.ComboBox {
                                id: mode
                                model: ["Entire screen", "Select region", "Application window"]
                                Layout.fillWidth: true
                                onActivated: source.currentIndex = 0
                            }
                            UI.Button { text: "Refresh"; enabled: !recorder.discovering; onClicked: recorder.refresh() }
                        }
                        UI.ComboBox {
                            id: source
                            Layout.fillWidth: true
                            model: mode.currentIndex === 2 ? recorder.windows : recorder.screens
                            textRole: "name"
                        }
                        UI.CheckBox { text: "Include mouse cursor"; checked: recorder.settings.cursor; onToggled: recorder.setSetting("cursor", checked) }
                    }
                }
                UI.GroupBox {
                    title: "Video"
                    Layout.fillWidth: true
                    enabled: root.idle
                    GridLayout {
                        anchors.fill: parent
                        columns: 2
                        Label { text: "Resolution" }
                        UI.ComboBox {
                            Layout.fillWidth: true
                            model: ["Native (no upscale)", "720p max", "1080p max", "1440p max", "2160p max"]
                            currentIndex: [0,720,1080,1440,2160].indexOf(recorder.settings.height)
                            onActivated: recorder.setSetting("height", [0,720,1080,1440,2160][currentIndex])
                        }
                        Label { text: "Frames per second" }
                        UI.SpinBox { from: 10; to: 120; stepSize: 5; editable: true; value: recorder.settings.fps; onValueModified: recorder.setSetting("fps",value) }
                        Label { text: "Bitrate (kbps)" }
                        UI.SpinBox { from: 500; to: 100000; stepSize: 500; editable: true; value: recorder.settings.bitrate; onValueModified: recorder.setSetting("bitrate",value) }
                        Label { text: "Encoding quality" }
                        UI.ComboBox { Layout.fillWidth: true; model: ["Fast", "Balanced", "High"]; currentIndex: recorder.settings.quality; onActivated: recorder.setSetting("quality",currentIndex) }
                        Label { text: "Encoder" }
                        UI.ComboBox { Layout.fillWidth: true; model: ["Prefer hardware automatically", "Software only (H.264)"]; currentIndex: recorder.settings.hardware ? 0 : 1; onActivated: recorder.setSetting("hardware",currentIndex===0) }
                    }
                }
                UI.GroupBox {
                    title: "Audio"
                    Layout.fillWidth: true
                    enabled: root.idle
                    ColumnLayout {
                        anchors.fill: parent
                        UI.CheckBox { text: "Record microphone"; checked: recorder.settings.micEnabled; onToggled: recorder.setSetting("micEnabled",checked) }
                        UI.ComboBox {
                            id: mic
                            Layout.fillWidth: true
                            enabled: recorder.settings.micEnabled && !recorder.discovering
                            textRole: "name"; valueRole: "id"; model: recorder.microphones
                            currentIndex: indexOfValue(recorder.settings.mic)
                            onActivated: recorder.setSetting("mic",currentValue)
                        }
                        UI.CheckBox { text: "Record system audio"; checked: recorder.settings.systemAudio; enabled: recorder.systemAvailable || checked; onToggled: recorder.setSetting("systemAudio",checked) }
                        Label { visible: recorder.discovering; text: "Discovering audio devices…"; color: root.muted }
                        Label { visible: !recorder.systemAvailable && !recorder.discovering; text: "No system audio source available."; color: root.muted }
                    }
                }
                UI.GroupBox {
                    title: "Settings"
                    Layout.fillWidth: true
                    enabled: root.idle
                    GridLayout {
                        anchors.fill: parent
                        columns: 2
                        Label { text: "Output directory" }
                        RowLayout {
                            Layout.fillWidth: true
                            UI.TextField { Layout.fillWidth: true; text: recorder.settings.output; onEditingFinished: recorder.setSetting("output",text) }
                            UI.Button { text: "Browse"; onClicked: folder.open() }
                        }
                        Label { text: "Theme" }
                        UI.ComboBox { model: ["System","Light","Dark"]; currentIndex: model.indexOf(recorder.settings.theme); onActivated: recorder.setSetting("theme",currentText) }
                        Label { text: "Open / stop shortcut" }
                        UI.TextField { Layout.fillWidth: true; text: recorder.settings.shortcut; onEditingFinished: recorder.setSetting("shortcut",text) }
                        Label { text: "Pause / resume shortcut" }
                        UI.TextField { Layout.fillWidth: true; text: recorder.settings.pauseShortcut; onEditingFinished: recorder.setSetting("pauseShortcut",text) }
                        Label { Layout.columnSpan: 2; Layout.fillWidth: true; wrapMode: Text.WordWrap; text: recorder.hotkeyStatus; color: root.muted }
                        UI.CheckBox { Layout.columnSpan: 2; text: "Start in background at login"; checked: recorder.settings.autostart; onToggled: recorder.setSetting("autostart",checked) }
                        Label { text: "Update feed (optional)" }
                        UI.TextField { Layout.fillWidth: true; text: recorder.settings.updateUrl; placeholderText: "https://…/release.json"; onEditingFinished: recorder.setSetting("updateUrl",text) }
                        Label { Layout.columnSpan: 2; Layout.fillWidth: true; text: updater.status; wrapMode: Text.WordWrap; color: root.muted }
                        RowLayout {
                            Layout.columnSpan: 2
                            UI.Button { text: "Check for updates"; onClicked: updater.check() }
                            UI.Button { text: "Install update"; enabled: updater.ready; onClicked: updater.install() }
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: recorder.platformLimits
                    color: root.muted
                    wrapMode: Text.WordWrap
                    font.pixelSize: 12
                }
            }
        }
        Label {
            Layout.fillWidth: true
            text: recorder.status
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 4
            elide: Text.ElideRight
            color: root.muted
        }
        RowLayout {
            Layout.fillWidth: true
            UI.Button { text: "Record"; visible: root.idle; enabled: source.currentIndex>=0; highlighted: true; onClicked: recorder.begin(mode.currentIndex,source.currentIndex) }
            UI.Button { text: root.paused ? "Resume" : "Pause"; visible: !root.idle; enabled: root.paused || root.recording; onClicked: recorder.pauseResume() }
            UI.Button { text: "Stop"; visible: !root.idle; enabled: recorder.state===1||recorder.state===2||recorder.state===3||recorder.state===4; highlighted: true; onClicked: recorder.stop() }
            UI.Button { text: "Recordings"; onClicked: recorder.openOutput() }
            UI.Button { text: "Play last"; enabled: recorder.lastFile.length>0; onClicked: recorder.openLast() }
            Item { Layout.fillWidth: true }
            UI.Button { text: "Hide"; onClicked: recorder.closeUi() }
            UI.Button { text: "Quit"; onClicked: recorder.quit() }
        }
    }
}
