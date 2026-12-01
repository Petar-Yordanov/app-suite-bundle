import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for ProgressBar, matching Findex's ThinProgressBar
// (rounded track, accent fill). Indeterminate mode shows a moving segment.
B.ProgressBar {
    id: control

    implicitHeight: 6

    background: Rectangle {
        implicitWidth: 160
        implicitHeight: 6
        radius: height / 2
        color: Theme.AppTheme.driveFree
    }

    contentItem: Item {
        implicitWidth: 160
        implicitHeight: 6
        clip: true

        Rectangle {
            visible: !control.indeterminate
            width: control.visualPosition * parent.width
            height: parent.height
            radius: height / 2
            color: Theme.AppTheme.accent
        }

        Rectangle {
            id: runner
            visible: control.indeterminate
            width: parent.width * 0.3
            height: parent.height
            radius: height / 2
            color: Theme.AppTheme.accent
            XAnimator on x {
                running: control.indeterminate && control.visible
                loops: Animation.Infinite
                from: -runner.width
                to: runner.parent.width
                duration: 1100
            }
        }
    }
}
