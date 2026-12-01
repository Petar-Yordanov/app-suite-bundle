import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for TabBar: title-bar coloured strip with a
// separator line, used with the shared TabButton.
B.TabBar {
    id: control

    spacing: Theme.Metrics.spacingXs
    leftPadding: Theme.Metrics.spacingSm
    rightPadding: Theme.Metrics.spacingSm
    topPadding: 4
    bottomPadding: 4
    font.pixelSize: Theme.Typography.bodyLg

    background: Rectangle {
        implicitHeight: Theme.Metrics.controlHeightLg + 8
        color: Theme.AppTheme.titleBg
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: Theme.Metrics.borderWidth
            color: Theme.AppTheme.border
        }
    }
}
