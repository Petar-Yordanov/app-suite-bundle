import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for SpinBox: a field with compact up/down steppers.
B.SpinBox {
    id: control

    implicitHeight: Theme.Metrics.controlHeightLg
    implicitWidth: Math.max(112, contentItem.implicitWidth + leftPadding + rightPadding)
    leftPadding: 10
    rightPadding: 30
    font.pixelSize: Theme.Typography.bodyLg
    hoverEnabled: true

    contentItem: TextInput {
        z: 2
        text: control.displayText
        font: control.font
        color: control.enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
        selectionColor: Theme.AppTheme.selected
        selectedTextColor: Theme.AppTheme.text
        horizontalAlignment: Qt.AlignLeft
        verticalAlignment: Qt.AlignVCenter
        readOnly: !control.editable
        validator: control.validator
        inputMethodHints: control.inputMethodHints
        selectByMouse: true
        clip: true
    }

    up.indicator: Rectangle {
        x: control.mirrored ? 1 : control.width - width - 1
        y: 1
        width: 26
        height: control.height / 2 - 1
        radius: Theme.Metrics.radiusSm
        color: control.up.pressed ? Theme.AppTheme.pressed
             : control.up.hovered ? Theme.AppTheme.hover : "transparent"
        Image {
            anchors.centerIn: parent
            width: Theme.Metrics.iconSm
            height: Theme.Metrics.iconSm
            source: "qrc:/SharedUI/assets/icons/" + (Theme.AppTheme.isDark ? "light/" : "dark/") + "keyboard-arrow-up.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
            opacity: enabled && control.value < control.to ? 1 : 0.4
        }
    }

    down.indicator: Rectangle {
        x: control.mirrored ? 1 : control.width - width - 1
        y: control.height / 2
        width: 26
        height: control.height / 2 - 1
        radius: Theme.Metrics.radiusSm
        color: control.down.pressed ? Theme.AppTheme.pressed
             : control.down.hovered ? Theme.AppTheme.hover : "transparent"
        Image {
            anchors.centerIn: parent
            width: Theme.Metrics.iconSm
            height: Theme.Metrics.iconSm
            source: "qrc:/SharedUI/assets/icons/" + (Theme.AppTheme.isDark ? "light/" : "dark/") + "keyboard-arrow-down.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
            opacity: enabled && control.value > control.from ? 1 : 0.4
        }
    }

    background: Rectangle {
        implicitWidth: 112
        implicitHeight: Theme.Metrics.controlHeightLg
        radius: Theme.Metrics.radiusMd
        color: control.enabled ? Theme.AppTheme.surface3 : Theme.AppTheme.surface2
        border.width: control.activeFocus ? 2 : Theme.Metrics.borderWidth
        border.color: control.activeFocus ? Theme.AppTheme.accent : Theme.AppTheme.border
        Rectangle {
            x: control.mirrored ? 27 : parent.width - 28
            y: 6
            width: 1
            height: parent.height - 12
            color: Theme.AppTheme.borderSoft
        }
    }
}
