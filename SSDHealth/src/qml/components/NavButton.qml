import QtQuick
import QtQuick.Controls
Button {
    id: control
    property bool selected: false
    property var colors
    implicitHeight: 44
    flat: true
    hoverEnabled: true
    background: Rectangle {
        radius: 9
        color: control.selected ? control.colors.highlight : (control.hovered ? control.colors.hover : "transparent")
    }
    contentItem: Text {
        text: control.text
        font.pixelSize: 14
        font.weight: control.selected ? Font.DemiBold : Font.Normal
        color: control.selected ? control.colors.accent : control.colors.foreground
        verticalAlignment: Text.AlignVCenter
        leftPadding: 14
    }
}
