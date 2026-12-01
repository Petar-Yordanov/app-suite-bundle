import QtQuick
import QtQuick.Controls.Basic as B

// Drop-in for ScrollView that uses the Findex scroll bars.
B.ScrollView {
    id: control

    B.ScrollBar.vertical: ScrollBar {
        id: verticalBar
        parent: control
        x: control.mirrored ? 0 : control.width - width
        y: control.topPadding
        height: control.availableHeight
        active: horizontalBar.active
    }

    B.ScrollBar.horizontal: ScrollBar {
        id: horizontalBar
        parent: control
        x: control.leftPadding
        y: control.height - height
        width: control.availableWidth
        active: verticalBar.active
    }
}
