import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for ToolTip (Findex BaseTooltip colours).
B.ToolTip {
    id: control

    delay: 450
    padding: 8
    topPadding: 6
    bottomPadding: 6
    font.pixelSize: Theme.Typography.caption
    font.bold: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: Theme.AppTheme.isDark ? "#f3f6fb" : "#1f2937"
        wrapMode: Text.Wrap
    }

    background: Rectangle {
        radius: Theme.Metrics.radiusMd
        color: Theme.AppTheme.isDark ? "#202938" : "#ffffff"
        border.color: Theme.AppTheme.isDark ? "#3a465c" : "#d7deea"
        border.width: Theme.Metrics.borderWidth
    }
}
