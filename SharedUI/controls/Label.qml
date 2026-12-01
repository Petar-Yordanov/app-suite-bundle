import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for Label: Findex text colour and body size.
B.Label {
    color: enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
    linkColor: Theme.AppTheme.accent
    font.pixelSize: Theme.Typography.bodyLg
}
