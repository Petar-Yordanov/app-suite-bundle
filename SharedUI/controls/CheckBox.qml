import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for CheckBox.
B.CheckBox {
    id: control

    font.pixelSize: Theme.Typography.body
    spacing: 7
    hoverEnabled: true

    indicator: Rectangle {
        implicitWidth: 17
        implicitHeight: 17
        x: control.text ? (control.mirrored ? control.width - width - control.rightPadding : control.leftPadding)
                        : control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        radius: 4
        color: control.checkState !== Qt.Unchecked ? Theme.AppTheme.accent
             : control.hovered ? Theme.AppTheme.hover : Theme.AppTheme.surface3
        border.color: control.visualFocus || control.checkState !== Qt.Unchecked
                      ? Theme.AppTheme.accent : Theme.AppTheme.border
        opacity: control.enabled ? 1 : 0.5
        Image {
            width: 13
            height: 13
            anchors.centerIn: parent
            source: "qrc:/SharedUI/assets/icons/light/check.png"
            visible: control.checkState === Qt.Checked
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
        }
        Rectangle {
            visible: control.checkState === Qt.PartiallyChecked
            anchors.centerIn: parent
            width: 9
            height: 2
            radius: 1
            color: "#ffffff"
        }
    }

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
        leftPadding: control.indicator && !control.mirrored ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored ? control.indicator.width + control.spacing : 0
    }
}
