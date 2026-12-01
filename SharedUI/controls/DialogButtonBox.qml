import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for DialogButtonBox: dialog action footer.
// Accept-role buttons (OK, Save, Yes, Open, ...) use the primary style.
B.DialogButtonBox {
    id: control

    spacing: Theme.Metrics.spacingMd
    padding: 12
    leftPadding: 18
    rightPadding: 18
    alignment: Qt.AlignRight

    delegate: Button {
        highlighted: B.DialogButtonBox.buttonRole === B.DialogButtonBox.AcceptRole
                     || B.DialogButtonBox.buttonRole === B.DialogButtonBox.YesRole
                     || B.DialogButtonBox.buttonRole === B.DialogButtonBox.ApplyRole
        implicitWidth: Math.max(76, implicitContentWidth + leftPadding + rightPadding)
    }

    background: Rectangle {
        implicitHeight: 54
        color: Theme.AppTheme.surface2
        radius: Theme.Metrics.radiusLg
        // Square off the top corners where the footer meets the content.
        Rectangle {
            width: parent.width
            height: parent.radius
            color: parent.color
        }
        Rectangle {
            width: parent.width
            height: Theme.Metrics.borderWidth
            color: Theme.AppTheme.borderSoft
        }
    }
}
