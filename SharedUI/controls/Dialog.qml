import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for Dialog: rounded popup surface, title header and
// action footer. standardButtons, accepted/rejected and custom footers
// behave exactly as with QtQuick.Controls Dialog.
B.Dialog {
    id: control

    padding: 18
    topPadding: 16
    font.pixelSize: Theme.Typography.bodyLg
    palette.window: Theme.AppTheme.popupBg
    palette.windowText: Theme.AppTheme.text
    palette.text: Theme.AppTheme.text
    palette.base: Theme.AppTheme.surface3
    palette.button: Theme.AppTheme.surface3
    palette.buttonText: Theme.AppTheme.text
    palette.highlight: Theme.AppTheme.accent
    palette.highlightedText: "#ffffff"
    palette.placeholderText: Theme.AppTheme.muted

    background: Rectangle {
        radius: Theme.Metrics.radiusLg
        color: Theme.AppTheme.popupBg
        border.color: Theme.AppTheme.border
        border.width: Theme.Metrics.borderWidth
    }

    header: Rectangle {
        visible: control.title !== ""
        implicitHeight: 48
        radius: Theme.Metrics.radiusLg
        color: Theme.AppTheme.surface2
        // Square off the bottom corners where the header meets the content.
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: parent.radius
            color: parent.color
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: Theme.Metrics.borderWidth
            color: Theme.AppTheme.borderSoft
        }
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            anchors.verticalCenter: parent.verticalCenter
            text: control.title
            elide: Text.ElideRight
            color: Theme.AppTheme.text
            font.pixelSize: Theme.Typography.subtitle
            font.weight: Font.DemiBold
        }
    }

    footer: DialogButtonBox {
        visible: count > 0
    }

    B.Overlay.modal: Rectangle {
        color: Theme.AppTheme.isDark ? "#99000000" : "#55000000"
    }
    B.Overlay.modeless: Rectangle {
        color: "transparent"
    }
}
