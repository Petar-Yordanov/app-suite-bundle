import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for Pane: a flat panel on the Findex surface colour
// (like Findex's sidebar / preview panes).
B.Pane {
    id: control

    padding: Theme.Metrics.spacingXl
    font.pixelSize: Theme.Typography.bodyLg
    palette.window: Theme.AppTheme.surface
    palette.windowText: Theme.AppTheme.text

    background: Rectangle {
        color: Theme.AppTheme.surface
    }
}
