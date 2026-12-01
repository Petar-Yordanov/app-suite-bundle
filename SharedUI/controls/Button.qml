import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for QtQuick.Controls Button. Same API as Button:
// text, icon, checkable/checked, highlighted (primary), flat, onClicked...
B.Button {
    id: control

    implicitHeight: Math.max(Theme.Metrics.controlHeightMd + 2, implicitContentHeight + topPadding + bottomPadding)
    leftPadding: 12
    rightPadding: 12
    topPadding: 4
    bottomPadding: 4
    spacing: Theme.Metrics.spacingSm
    font.pixelSize: Theme.Typography.body
    hoverEnabled: true
    icon.width: Theme.Metrics.iconMd - 1
    icon.height: Theme.Metrics.iconMd - 1

    readonly property bool primary: control.highlighted || (control.checkable && control.checked)

    contentItem: Item {
        id: content
        readonly property bool hasIcon: control.icon.source.toString() !== ""
        readonly property real iconSpace: hasIcon ? control.icon.width + (control.text !== "" ? control.spacing : 0) : 0
        implicitWidth: iconSpace + label.implicitWidth
        implicitHeight: Math.max(label.implicitHeight, hasIcon ? control.icon.height : 0)
        Row {
            anchors.centerIn: parent
            spacing: content.hasIcon && control.text !== "" ? control.spacing : 0
            Image {
                anchors.verticalCenter: parent.verticalCenter
                visible: content.hasIcon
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
                id: label
                anchors.verticalCenter: parent.verticalCenter
                text: control.text
                font: control.font
                color: !control.enabled ? Theme.AppTheme.disabledText
                     : control.primary ? Theme.AppTheme.accent : Theme.AppTheme.text
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
                width: Math.min(implicitWidth, Math.max(0, content.width - content.iconSpace))
            }
        }
    }

    background: Rectangle {
        implicitWidth: 64
        implicitHeight: Theme.Metrics.controlHeightMd + 2
        radius: Theme.Metrics.radiusSm
        color: !control.enabled ? (control.flat ? "transparent" : Theme.AppTheme.surface2)
             : control.down ? Theme.AppTheme.pressed
             : control.hovered ? Theme.AppTheme.hover
             : control.primary ? Theme.AppTheme.selectedSoft
             : control.flat ? "transparent" : Theme.AppTheme.surface3
        border.width: control.visualFocus || control.primary || !control.flat
                      || (control.hovered && control.enabled) ? Theme.Metrics.borderWidth : 0
        border.color: control.visualFocus ? Theme.AppTheme.accent
                    : control.primary ? Theme.AppTheme.menuHighlightBorder
                    : Theme.AppTheme.border
        opacity: control.enabled ? 1 : 0.6
        Behavior on color { ColorAnimation { duration: 90 } }
    }
}
