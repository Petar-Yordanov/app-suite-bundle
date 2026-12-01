import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for TextField (address/search field look).
B.TextField {
    id: control

    implicitHeight: Theme.Metrics.controlHeightLg
    font.pixelSize: Theme.Typography.bodyLg
    color: enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
    placeholderTextColor: Theme.AppTheme.muted
    selectionColor: Theme.AppTheme.selected
    selectedTextColor: Theme.AppTheme.text
    leftPadding: 10
    rightPadding: 10
    verticalAlignment: TextInput.AlignVCenter

    background: Rectangle {
        implicitWidth: 160
        implicitHeight: Theme.Metrics.controlHeightLg
        radius: Theme.Metrics.radiusMd
        color: control.enabled ? Theme.AppTheme.surface3 : Theme.AppTheme.surface2
        border.width: control.activeFocus ? 2 : Theme.Metrics.borderWidth
        border.color: control.activeFocus ? Theme.AppTheme.accent
                    : control.hovered ? Theme.AppTheme.separator : Theme.AppTheme.border
    }
}
