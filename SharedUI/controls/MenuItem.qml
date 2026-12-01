import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for MenuItem (Findex StyledMenuItem look).
B.MenuItem {
    id: control

    implicitWidth: Math.max(184, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: 36
    leftPadding: 14
    rightPadding: 14
    spacing: Theme.Metrics.spacingMd
    font.pixelSize: Theme.Typography.bodyLg
    hoverEnabled: true

    contentItem: Item {
        implicitWidth: label.implicitWidth + (control.checkable ? 22 : 0)
                       + (control.subMenu ? 18 : 0)
        implicitHeight: label.implicitHeight
        Image {
            id: check
            visible: control.checkable && control.checked
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.Metrics.iconSm
            height: Theme.Metrics.iconSm
            source: "qrc:/SharedUI/assets/icons/" + (Theme.AppTheme.isDark ? "light/" : "dark/") + "check.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
        }
        Text {
            id: label
            anchors.left: parent.left
            anchors.leftMargin: control.checkable ? 22 : 0
            anchors.right: parent.right
            anchors.rightMargin: control.subMenu ? 18 : 0
            anchors.verticalCenter: parent.verticalCenter
            text: control.text
            font: control.font
            color: control.enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        Image {
            visible: !!control.subMenu
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.Metrics.iconSm
            height: Theme.Metrics.iconSm
            source: "qrc:/SharedUI/assets/icons/" + (Theme.AppTheme.isDark ? "light/" : "dark/") + "chevron-right.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
        }
    }

    indicator: Item { }
    arrow: Item { }

    background: Rectangle {
        implicitWidth: 184
        implicitHeight: 36
        radius: Theme.Metrics.radiusSm
        color: !control.enabled ? "transparent"
             : control.down ? (Theme.AppTheme.isDark ? "#2d394a" : "#d7e3f7")
             : control.highlighted || control.hovered ? Theme.AppTheme.menuHighlight : "transparent"
        border.color: (control.highlighted || control.hovered) && control.enabled
                      ? Theme.AppTheme.menuHighlightBorder : "transparent"
        border.width: (control.highlighted || control.hovered) && control.enabled ? Theme.Metrics.borderWidth : 0
        opacity: control.enabled ? 1.0 : 0.6
    }
}
