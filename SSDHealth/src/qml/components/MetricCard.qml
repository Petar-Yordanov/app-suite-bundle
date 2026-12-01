import QtQuick
import QtQuick.Layouts
Rectangle {
    id: card
    property string label: ""
    property string value: "Unavailable"
    property string detail: ""
    property var colors
    implicitHeight: 115
    implicitWidth: 215
    radius: 13
    color: colors.panel
    border.color: colors.border
    ColumnLayout {
        anchors.fill: parent;anchors.margins: 17;spacing: 6
        Text { text: card.label;color: colors.muted;font.pixelSize: 12 }
        Text { text: card.value;color: colors.foreground;font.pixelSize: 21;font.weight: Font.DemiBold;elide: Text.ElideRight;Layout.fillWidth:true }
        Text { text: card.detail;color: colors.muted;font.pixelSize: 11;elide: Text.ElideRight;Layout.fillWidth:true }
    }
}
