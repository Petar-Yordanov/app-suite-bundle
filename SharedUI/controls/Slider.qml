import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for Slider: thin track like Findex's drive usage
// bars, accent fill and a small round handle.
B.Slider {
    id: control

    hoverEnabled: true

    background: Item {
        x: control.leftPadding
        y: control.topPadding
        implicitWidth: control.horizontal ? 160 : 16
        implicitHeight: control.horizontal ? 16 : 160
        width: control.availableWidth
        height: control.availableHeight

        Rectangle {
            id: track
            x: control.horizontal ? 0 : (parent.width - width) / 2
            y: control.horizontal ? (parent.height - height) / 2 : 0
            width: control.horizontal ? parent.width : 4
            height: control.horizontal ? 4 : parent.height
            radius: 2
            color: Theme.AppTheme.driveFree

            Rectangle {
                x: 0
                y: control.horizontal ? 0 : control.visualPosition * parent.height
                width: control.horizontal ? control.position * parent.width : parent.width
                height: control.horizontal ? parent.height : (1 - control.visualPosition) * parent.height
                radius: 2
                color: control.enabled ? Theme.AppTheme.accent : Theme.AppTheme.disabledText
            }
        }
    }

    handle: Rectangle {
        x: control.leftPadding + (control.horizontal
             ? control.visualPosition * (control.availableWidth - width)
             : (control.availableWidth - width) / 2)
        y: control.topPadding + (control.horizontal
             ? (control.availableHeight - height) / 2
             : control.visualPosition * (control.availableHeight - height))
        implicitWidth: 14
        implicitHeight: 14
        radius: 7
        color: control.pressed ? Theme.AppTheme.pressed : Theme.AppTheme.surface3
        border.width: control.visualFocus || control.hovered || control.pressed ? 2 : Theme.Metrics.borderWidth
        border.color: control.enabled ? Theme.AppTheme.accent : Theme.AppTheme.border
    }
}
