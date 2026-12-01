import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for TextArea.
B.TextArea {
    id: control

    font.pixelSize: Theme.Typography.bodyLg
    color: enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
    placeholderTextColor: Theme.AppTheme.muted
    selectionColor: Theme.AppTheme.selected
    selectedTextColor: Theme.AppTheme.text
    padding: 8

    background: Rectangle {
        implicitWidth: 200
        implicitHeight: 40
        radius: Theme.Metrics.radiusSm
        color: control.enabled ? Theme.AppTheme.surface3 : Theme.AppTheme.surface2
        border.width: control.activeFocus ? 2 : Theme.Metrics.borderWidth
        border.color: control.activeFocus ? Theme.AppTheme.accent : Theme.AppTheme.border
    }
}
