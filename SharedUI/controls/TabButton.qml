import QtQuick
import QtQuick.Controls.Basic as B
import "../theme" as Theme

// Findex-styled drop-in for TabButton. Colours, radius and borders follow
// Findex's title-bar tabs (qml/app/titlebar/tabs/TabButton.qml).
B.TabButton {
    id: control

    implicitHeight: Theme.Metrics.controlHeightLg
    leftPadding: 14
    rightPadding: 14
    font.pixelSize: Theme.Typography.bodyLg
    hoverEnabled: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.enabled ? Theme.AppTheme.text : Theme.AppTheme.disabledText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitHeight: Theme.Metrics.controlHeightLg
        radius: 9
        color: control.checked
               ? (control.down
                    ? (Theme.AppTheme.isDark ? "#2a3342" : "#e7edf8")
                    : control.hovered
                      ? (Theme.AppTheme.isDark ? "#242c3a" : "#f4f7fc")
                      : (Theme.AppTheme.isDark ? "#202633" : "#ffffff"))
               : (control.down
                    ? (Theme.AppTheme.isDark ? "#2b3443" : "#dde5f0")
                    : control.hovered
                      ? (Theme.AppTheme.isDark ? "#252e3c" : "#e7edf5")
                      : (Theme.AppTheme.isDark ? "#1b2230" : "#e9edf2"))
        border.color: control.visualFocus
                      ? Theme.AppTheme.accent
                      : control.checked
                        ? Theme.AppTheme.border
                        : (Theme.AppTheme.isDark ? "#2b3443" : "#cfd6df")
        border.width: Theme.Metrics.borderWidth
    }
}
