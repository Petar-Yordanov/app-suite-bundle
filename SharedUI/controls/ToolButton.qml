import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for ToolButton: borderless until hovered, like
// Findex's IconButton/command bar. Same API as ToolButton.
B.ToolButton {
    id: control

    implicitHeight: Math.max(Theme.Metrics.controlHeightMd, implicitContentHeight + topPadding + bottomPadding)
    implicitWidth: Math.max(Theme.Metrics.controlHeightMd, implicitContentWidth + leftPadding + rightPadding)
    leftPadding: 8
    rightPadding: 8
    topPadding: 2
    bottomPadding: 2
    spacing: Theme.Metrics.spacingSm
    font.pixelSize: Theme.Typography.body
    hoverEnabled: true
    icon.width: Theme.Metrics.iconMd
    icon.height: Theme.Metrics.iconMd

    readonly property bool active: control.highlighted || (control.checkable && control.checked)

    contentItem: Item {
        implicitWidth: row.implicitWidth
        implicitHeight: row.implicitHeight
        Row {
            id: row
            anchors.centerIn: parent
            spacing: control.icon.source.toString() !== "" && control.text !== "" ? control.spacing : 0
            Image {
                anchors.verticalCenter: parent.verticalCenter
                visible: control.icon.source.toString() !== ""
                source: control.icon.source
                width: visible ? control.icon.width : 0
                height: control.icon.height
                sourceSize.width: control.icon.width
                sourceSize.height: control.icon.height
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: control.text
                font: control.font
                color: !control.enabled ? Theme.AppTheme.disabledText
                     : control.active ? Theme.AppTheme.accent : Theme.AppTheme.text
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    background: Rectangle {
        implicitWidth: Theme.Metrics.controlHeightMd
        implicitHeight: Theme.Metrics.controlHeightMd
        radius: Theme.Metrics.radiusMd
        color: control.down ? Theme.AppTheme.pressed
             : control.hovered && control.enabled ? Theme.AppTheme.hover
             : control.active ? Theme.AppTheme.selected : "transparent"
        border.width: control.visualFocus || control.active ? Theme.Metrics.borderWidth : 0
        border.color: control.visualFocus ? Theme.AppTheme.accent : Theme.AppTheme.menuHighlightBorder
        opacity: control.enabled ? 1 : 0.6
        Behavior on color { ColorAnimation { duration: 90 } }
    }
}
