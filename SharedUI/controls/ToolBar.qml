import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for ToolBar, after Findex's command bar: title-bar
// colour with a separator line on the edge facing the content.
B.ToolBar {
    id: control

    padding: Theme.Metrics.spacingSm
    font.pixelSize: Theme.Typography.bodyLg

    background: Rectangle {
        implicitHeight: Theme.Metrics.controlHeightXl
        color: Theme.AppTheme.titleBg
        Rectangle {
            width: parent.width
            height: Theme.Metrics.borderWidth
            anchors.bottom: control.position === B.ToolBar.Header ? parent.bottom : undefined
            anchors.top: control.position === B.ToolBar.Footer ? parent.top : undefined
            color: Theme.AppTheme.border
        }
    }
}
