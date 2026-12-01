import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for ItemDelegate (list rows, combo box entries):
// menu highlight with a soft border on hover / selection.
B.ItemDelegate {
    id: control

    implicitHeight: Math.max(Theme.Metrics.controlHeightLg, implicitContentHeight + topPadding + bottomPadding)
    leftPadding: 10
    rightPadding: 10
    topPadding: 4
    bottomPadding: 4
    font.pixelSize: Theme.Typography.bodyLg
    hoverEnabled: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        implicitWidth: 100
        implicitHeight: Theme.Metrics.controlHeightLg
        radius: Theme.Metrics.radiusSm
        color: control.down ? Theme.AppTheme.pressed
             : control.highlighted ? Theme.AppTheme.selected
             : control.hovered && control.enabled ? Theme.AppTheme.menuHighlight : "transparent"
        border.width: (control.highlighted || control.hovered) && control.enabled ? Theme.Metrics.borderWidth : 0
        border.color: Theme.AppTheme.menuHighlightBorder
    }
}
