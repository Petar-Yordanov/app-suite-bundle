import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id:page
    property var colors
    ColumnLayout {anchors.fill:parent;spacing:13
        Text {text:"Device alerts";color:colors.foreground;font.pixelSize:26;font.weight:Font.DemiBold}
        Text {text:"Firmware warnings and configurable temperature, spare and write-rate thresholds. Firmware spare threshold takes priority. Alerts persist locally and are rate-limited.";color:colors.muted;font.pixelSize:12;wrapMode:Text.Wrap;Layout.fillWidth:true}
        Text {visible:monitor.alerts.length===0;text:"No recent alerts recorded. This does not imply that unavailable hardware metrics are healthy.";color:colors.muted;wrapMode:Text.Wrap;Layout.fillWidth:true}
        ListView {id:list;Layout.fillWidth:true;Layout.fillHeight:true;clip:true;spacing:9;model:monitor.alerts.slice().reverse()
            delegate:Rectangle {required property var modelData;width:list.width;implicitHeight:88;radius:12;color:colors.panel;border.color:colors.border
                Rectangle {x:0;y:0;height:parent.height;width:4;radius:2;color:modelData.severity==="critical"?colors.warning:colors.accent}
                ColumnLayout {anchors.fill:parent;anchors.margins:14;spacing:5
                    Text {text:modelData.title+" · "+modelData.device;color:colors.foreground;font.pixelSize:15;font.weight:Font.DemiBold;Layout.fillWidth:true;elide:Text.ElideRight}
                    Text {text:modelData.detail;color:colors.muted;font.pixelSize:12;Layout.fillWidth:true;wrapMode:Text.Wrap}
                    Text {text:modelData.time;color:colors.muted;font.pixelSize:10}
                }
            }
        }
    }
}
