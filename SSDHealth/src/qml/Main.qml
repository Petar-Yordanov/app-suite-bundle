import QtQuick
import QtQuick.Controls
import "qrc:/SharedUI/theme" as Theme
import "qrc:/SharedUI/controls" as UI
import QtQuick.Layouts
import "components"
import "pages"
ApplicationWindow {
    id:app
    width:1220;height:800;minimumWidth:850;minimumHeight:580;visible:true
    title:"SSDHealth · Storage health & writes"
    onClosing: function(event) { if (desktop.hideToTray()) event.accepted = false }
    property int currentPage:0
    readonly property bool dark:monitor.darkTheme
    // Findex theme (SharedUI) follows the SSDHealth dark/light preference.
    Binding { target: Theme.AppTheme; property: "mode"; value: app.dark ? "Dark" : "Light" }
    readonly property var colors:({bg:Theme.AppTheme.bg,panel:Theme.AppTheme.surface3,border:Theme.AppTheme.border,foreground:Theme.AppTheme.text,muted:Theme.AppTheme.muted,accent:Theme.AppTheme.accent,highlight:Theme.AppTheme.selected,hover:Theme.AppTheme.hover,warning:dark?"#f4a46e":"#bd581e"})
    color:colors.bg
    RowLayout {anchors.fill:parent;spacing:0
        Rectangle {Layout.preferredWidth:220;Layout.fillHeight:true;color:colors.panel
            ColumnLayout {anchors.fill:parent;anchors.margins:14;spacing:5
                Text {text:"◉  SSDHealth";color:colors.foreground;font.pixelSize:20;font.weight:Font.Bold;Layout.bottomMargin:29;Layout.topMargin:12}
                Repeater {model:["Overview","Drives","Processes","History","Alerts","Settings"]
                    delegate:NavButton {required property string modelData;required property int index
                        text:modelData;selected:app.currentPage===index;colors:app.colors;Layout.fillWidth:true
                        onClicked:app.currentPage=index
                    }
                }
                Item {Layout.fillHeight:true}
                Rectangle {Layout.fillWidth:true;height:1;color:colors.border}
                Text {text:"Local, read-only monitor";color:colors.muted;font.pixelSize:11;Layout.leftMargin:9;Layout.topMargin:8}
                Text {text:monitor.busy?"● Refreshing":monitor.paused?"● Paused":"● Monitoring";color:monitor.busy?colors.accent:colors.muted;font.pixelSize:11;Layout.leftMargin:9;Layout.bottomMargin:12}
            }
        }
        ColumnLayout {Layout.fillWidth:true;Layout.fillHeight:true;spacing:0
            Rectangle {Layout.fillWidth:true;Layout.preferredHeight:68;color:colors.bg
                RowLayout {anchors.fill:parent;anchors.leftMargin:24;anchors.rightMargin:25
                    Text {text:"Device telemetry";color:colors.muted;font.pixelSize:13;Layout.fillWidth:true}
                    UI.Button {text:app.dark?"Light mode":"Dark mode";onClicked:monitor.darkTheme=!monitor.darkTheme}
                    UI.Button {text:monitor.paused?"Resume":"Pause";onClicked:monitor.paused=!monitor.paused;Accessible.name:text}
                    UI.Button {text:monitor.busy?"Refreshing…":"Refresh now";enabled:!monitor.busy;onClicked:monitor.refresh()}
                    UI.Button {text:"Quit";onClicked:desktop.quit();Accessible.name:"Quit SSDHealth and stop monitoring"}
                }
            }
            Rectangle {visible:monitor.error!=="";Layout.fillWidth:true;implicitHeight:42;color:colors.highlight
                RowLayout {anchors.fill:parent;anchors.leftMargin:18;anchors.rightMargin:18
                    Text {text:monitor.error;color:colors.warning;Layout.fillWidth:true;elide:Text.ElideRight}
                    UI.Button {text:"Dismiss";flat:true;onClicked:monitor.clearError()}
                }
            }
            Rectangle {visible:monitor.alertBanner!=="";Layout.fillWidth:true;implicitHeight:48;color:colors.highlight
                RowLayout {anchors.fill:parent;anchors.leftMargin:18;anchors.rightMargin:18
                    Text {text:monitor.alertBanner;color:colors.warning;Layout.fillWidth:true;elide:Text.ElideRight;Accessible.name:text}
                    UI.Button {text:"View alerts";flat:true;onClicked:app.currentPage=4}
                    UI.Button {text:"Dismiss";flat:true;onClicked:monitor.dismissAlertBanner()}
                }
            }
            Item {Layout.fillWidth:true;Layout.fillHeight:true;Layout.leftMargin:23;Layout.rightMargin:23;Layout.bottomMargin:20
                StackLayout {anchors.fill:parent;currentIndex:app.currentPage
                    OverviewPage {colors:app.colors}
                    DrivesPage {colors:app.colors}
                    ProcessesPage {colors:app.colors}
                    HistoryPage {colors:app.colors}
                    AlertsPage {colors:app.colors}
                    SettingsPage {colors:app.colors}
                }
            }
        }
    }
}
