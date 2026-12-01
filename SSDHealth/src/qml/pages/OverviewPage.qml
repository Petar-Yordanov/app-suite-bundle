import QtQuick
import QtQuick.Controls
import "qrc:/SharedUI/controls" as UI
import QtQuick.Layouts
import "../components"
Item {
    id: page
    property var colors
    UI.ScrollView {
        anchors.fill: parent;clip: true
        ColumnLayout {
            width: page.width-20;spacing: 18
            Text { text:"Storage overview";color: colors.foreground;font.pixelSize: 26;font.weight: Font.DemiBold }
            Text { text:"Physical device health and observed operating-system disk writes";color: colors.muted;font.pixelSize: 13;wrapMode:Text.Wrap;Layout.fillWidth:true }
            Flow {
                Layout.fillWidth: true;spacing: 12
                MetricCard {colors:page.colors;label:"Discovered drives";value:String(monitor.drives.length);detail:"Includes mapped/virtual devices"}
                MetricCard {colors:page.colors;label:"Processes observed";value:String(monitor.processes.length);detail:monitor.unreadable+" permission-limited / unavailable"}
                MetricCard {colors:page.colors;label:"Recent alerts";value:String(monitor.alerts.length);detail:"Device-reported warnings prioritized"}
            }
            Text { text:"Drives";color:colors.foreground;font.pixelSize:19;font.weight:Font.DemiBold }
            Text { visible:monitor.drives.length===0;text: monitor.busy?"Discovering devices…":"No supported drives were discovered on this system.";color:colors.muted;Layout.fillWidth:true;wrapMode:Text.Wrap }
            Repeater {
                model:monitor.drives
                delegate:Rectangle {
                    required property var modelData
                    Layout.fillWidth:true;implicitHeight:108;radius:12;color:colors.panel;border.color:colors.border
                    RowLayout {
                        anchors.fill:parent;anchors.margins:17;spacing:18
                        ColumnLayout {Layout.fillWidth:true;spacing:7
                            Text {text:modelData.model;color:colors.foreground;font.pixelSize:16;font.weight:Font.DemiBold;elide:Text.ElideRight;Layout.fillWidth:true}
                            Text {text:modelData.bus+"  ·  "+modelData.capacity+"  ·  "+(modelData.physical?"Physical":"Virtual / mapped");color:colors.muted;font.pixelSize:12;elide:Text.ElideRight;Layout.fillWidth:true}
                            Text {text:"SMART: "+modelData.smartState+" · Firmware status: "+modelData.health;color:colors.muted;font.pixelSize:12;Layout.fillWidth:true;elide:Text.ElideRight}
                        }
                        ColumnLayout {spacing:5
                            Text {text:modelData.tempText;color:colors.foreground;font.pixelSize:16;font.weight:Font.Medium;Layout.alignment:Qt.AlignRight}
                            Text {text:modelData.writeRateText;color:colors.muted;font.pixelSize:12;Layout.alignment:Qt.AlignRight}
                        }
                    }
                }
            }
            Text {text:"Top observed writers";color:colors.foreground;font.pixelSize:19;font.weight:Font.DemiBold}
            Text {visible:monitor.processes.length===0;text:"Waiting for a second process sample or access is restricted.";color:colors.muted}
            Repeater {
                model:monitor.processes.slice(0,7)
                delegate:Rectangle {
                    required property var modelData
                    Layout.fillWidth:true;implicitHeight:46;radius:8;color:colors.panel
                    RowLayout {anchors.fill:parent;anchors.leftMargin:14;anchors.rightMargin:14
                        Text{text:modelData.name+"  ·  PID "+modelData.pid;color:colors.foreground;Layout.fillWidth:true;elide:Text.ElideRight;font.pixelSize:13}
                        Text{text:modelData.writeRateText;color:colors.accent;font.pixelSize:13}
                    }
                }
            }
            Text {text:"Process activity uses OS counters; it cannot identify physical NAND wear or reliably map each write to a specific SSD.";color:colors.muted;font.pixelSize:12;wrapMode:Text.Wrap;Layout.fillWidth:true}
        }
    }
}
