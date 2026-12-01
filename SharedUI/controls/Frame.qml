import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for Frame: bordered, rounded card.
B.Frame {
    id: control

    padding: Theme.Metrics.spacingXl
    font.pixelSize: Theme.Typography.bodyLg

    background: Rectangle {
        radius: Theme.Metrics.radiusLg
        color: Theme.AppTheme.surface3
        border.color: Theme.AppTheme.border
        border.width: Theme.Metrics.borderWidth
    }
}
