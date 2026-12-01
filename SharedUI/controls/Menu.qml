import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for Menu (Findex StyledMenu look). Same API as
// Menu: MenuItem / Action / MenuSeparator children, popup(), open().
B.Menu {
    id: control

    padding: 8
    margins: 6
    overlap: 1
    font.pixelSize: Theme.Typography.bodyLg

    delegate: MenuItem { }

    contentItem: ListView {
        implicitHeight: contentHeight
        model: control.contentModel
        interactive: contentHeight > height
        clip: true
        currentIndex: control.currentIndex
        B.ScrollIndicator.vertical: B.ScrollIndicator { }
    }

    background: Rectangle {
        implicitWidth: 184
        implicitHeight: 36
        radius: Theme.Metrics.radiusLg
        color: Theme.AppTheme.popupBg
        border.color: Theme.AppTheme.border
        border.width: Theme.Metrics.borderWidth
    }

    B.Overlay.modal: Rectangle { color: "transparent" }
    B.Overlay.modeless: Rectangle { color: "transparent" }
}
