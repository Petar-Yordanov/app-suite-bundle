import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for MenuSeparator (Findex StyledMenuSeparator look).
B.MenuSeparator {
    id: control

    leftPadding: 10
    rightPadding: 10
    topPadding: 3
    bottomPadding: 3

    contentItem: Rectangle {
        implicitWidth: 164
        implicitHeight: 1
        color: Theme.AppTheme.separator
    }
}
