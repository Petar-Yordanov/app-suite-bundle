import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for BusyIndicator (accent spinner).
B.BusyIndicator {
    id: control

    implicitWidth: 28
    implicitHeight: 28

    contentItem: Item {
        implicitWidth: 28
        implicitHeight: 28
        opacity: control.running ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { OpacityAnimator { duration: 200 } }

        Item {
            id: spinner
            anchors.centerIn: parent
            width: Math.min(parent.width, parent.height)
            height: width
            RotationAnimator on rotation {
                running: control.visible && control.running
                loops: Animation.Infinite
                from: 0
                to: 360
                duration: 950
            }
            Repeater {
                model: 8
                Rectangle {
                    required property int index
                    width: Math.max(2, spinner.width / 9)
                    height: spinner.height / 3.5
                    radius: width / 2
                    color: Theme.AppTheme.accent
                    opacity: (index + 1) / 9
                    x: (spinner.width - width) / 2
                    y: 0
                    transform: Rotation {
                        origin.x: width / 2
                        origin.y: spinner.height / 2
                        angle: index * 45
                    }
                }
            }
        }
    }
}
