import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for GroupBox: a rounded card with a small bold
// section title above its content.
B.GroupBox {
    id: control

    padding: Theme.Metrics.spacingXl
    topPadding: Theme.Metrics.spacingXl + (implicitLabelWidth > 0 ? implicitLabelHeight + Theme.Metrics.spacingSm : 0)
    font.pixelSize: Theme.Typography.bodyLg

    label: Text {
        x: control.leftPadding
        y: Theme.Metrics.spacingLg
        width: control.availableWidth
        text: control.title
        font.pixelSize: Theme.Typography.body
        font.weight: Font.DemiBold
        color: Theme.AppTheme.muted
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: Theme.Metrics.radiusLg
        color: Theme.AppTheme.surface3
        border.color: Theme.AppTheme.border
        border.width: Theme.Metrics.borderWidth
    }
}
