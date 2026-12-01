import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for ScrollBar (thin rounded thumb, soft track).
B.ScrollBar {
    id: control

    minimumSize: 0.08
    padding: 2

    contentItem: Rectangle {
        implicitWidth: 6
        implicitHeight: 6
        radius: Math.min(width, height) / 2
        color: control.pressed ? Theme.AppTheme.scrollbarThumbPressed
             : control.hovered ? Theme.AppTheme.scrollbarThumbHover
             : Theme.AppTheme.scrollbarThumb
        opacity: control.policy === B.ScrollBar.AlwaysOn || (control.active && control.size < 1.0) ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 160 } }
    }

    background: Rectangle {
        implicitWidth: Theme.Metrics.scrollbarThickness
        implicitHeight: Theme.Metrics.scrollbarThickness
        radius: 5
        color: Theme.AppTheme.scrollbarTrack
        opacity: control.policy === B.ScrollBar.AlwaysOn || (control.active && control.size < 1.0) ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 160 } }
    }
}
