import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for ComboBox. Same API as ComboBox; editable combo
// boxes keep their text input.
B.ComboBox {
    id: control

    implicitHeight: Theme.Metrics.controlHeightLg
    leftPadding: 10
    rightPadding: 28
    font.pixelSize: Theme.Typography.bodyLg
    hoverEnabled: true

    contentItem: B.TextField {
        leftPadding: 0
        rightPadding: 0
        topPadding: 0
        bottomPadding: 0
        text: control.editable ? control.editText : control.displayText
        enabled: control.editable
        autoScroll: control.editable
        readOnly: control.down
        inputMethodHints: control.inputMethodHints
        validator: control.validator
        selectByMouse: control.selectTextByMouse
        font: control.font
        color: control.enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
        selectionColor: Theme.AppTheme.selected
        selectedTextColor: Theme.AppTheme.text
        verticalAlignment: Text.AlignVCenter
        background: Item {}
    }

    indicator: Image {
        x: control.mirrored ? 7 : control.width - width - 7
        y: (control.height - height) / 2
        width: Theme.Metrics.iconMd
        height: Theme.Metrics.iconMd
        source: "qrc:/SharedUI/assets/icons/" + (Theme.AppTheme.isDark ? "light/" : "dark/") + "keyboard-arrow-down.png"
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
        opacity: control.enabled ? 1 : 0.45
    }

    background: Rectangle {
        implicitWidth: 140
        implicitHeight: Theme.Metrics.controlHeightLg
        radius: Theme.Metrics.radiusMd
        color: !control.enabled ? Theme.AppTheme.surface2
             : control.down ? Theme.AppTheme.pressed
             : control.hovered && !control.editable ? Theme.AppTheme.hover : Theme.AppTheme.surface3
        border.color: control.activeFocus ? Theme.AppTheme.accent : Theme.AppTheme.border
        border.width: control.activeFocus ? 2 : Theme.Metrics.borderWidth
    }

    delegate: ItemDelegate {
        width: ListView.view ? ListView.view.width : control.width
        text: control.textAt(index)
        highlighted: control.highlightedIndex === index
        hoverEnabled: control.hoverEnabled
    }

    popup: B.Popup {
        y: control.height + 3
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding, 320)
        padding: 5
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.delegateModel
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            B.ScrollBar.vertical: ScrollBar { }
        }
        background: Rectangle {
            color: Theme.AppTheme.popupBg
            radius: Theme.Metrics.radiusLg
            border.color: Theme.AppTheme.border
            border.width: Theme.Metrics.borderWidth
        }
    }
}
