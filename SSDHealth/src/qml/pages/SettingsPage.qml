import QtQuick
import QtQuick.Controls
import "qrc:/SharedUI/controls" as UI
import QtQuick.Layouts
Item {
    id:page
    property var colors
    UI.ScrollView {id:settingsScroll;anchors.fill:parent;clip:true
    ColumnLayout {width:settingsScroll.availableWidth;spacing:18
        Text {text:"Settings & diagnostics";color:colors.foreground;font.pixelSize:26;font.weight:Font.DemiBold}
        Rectangle {Layout.fillWidth:true;implicitHeight:130;radius:12;color:colors.panel;border.color:colors.border
            ColumnLayout {anchors.fill:parent;anchors.margins:18;spacing:9
                Text {text:"Sampling interval";color:colors.foreground;font.pixelSize:15;font.weight:Font.DemiBold}
                RowLayout {spacing:12
                    UI.SpinBox {from:1;to:60;value:Math.round(monitor.intervalMs/1000);editable:true;onValueModified:monitor.intervalMs=value*1000}
                    Text {text:"seconds · SMART refresh is limited to once per 90 seconds unless manually refreshed";color:colors.muted;font.pixelSize:12;Layout.fillWidth:true;wrapMode:Text.Wrap}
                }
            }
        }
        Rectangle {Layout.fillWidth:true;implicitHeight:190;radius:12;color:colors.panel;border.color:colors.border
            ColumnLayout {anchors.fill:parent;anchors.margins:18;spacing:8
                Text {text:"Alert thresholds";color:colors.foreground;font.pixelSize:15;font.weight:Font.DemiBold}
                RowLayout {spacing:10
                    Text {text:"Temperature";color:colors.muted;Layout.preferredWidth:160}
                    UI.SpinBox {from:35;to:100;value:monitor.alertTempC;editable:true;onValueModified:monitor.alertTempC=value}
                    Text {text:"°C";color:colors.muted}
                }
                RowLayout {spacing:10
                    Text {text:"Available spare";color:colors.muted;Layout.preferredWidth:160}
                    UI.SpinBox {from:1;to:100;value:monitor.alertSparePercent;editable:true;onValueModified:monitor.alertSparePercent=value}
                    Text {text:"% (used if firmware threshold unavailable)";color:colors.muted}
                }
                RowLayout {spacing:10
                    Text {text:"OS write-rate warning";color:colors.muted;Layout.preferredWidth:160}
                    UI.SpinBox {from:0;to:100000;value:monitor.alertWriteMiB;editable:true;onValueModified:monitor.alertWriteMiB=value}
                    Text {text:"MiB/s · 0 disables · not NAND wear";color:colors.muted}
                }
            }
        }
        Rectangle {Layout.fillWidth:true;implicitHeight:135;radius:12;color:colors.panel;border.color:colors.border
            ColumnLayout {anchors.fill:parent;anchors.margins:18;spacing:10
                Text {text:"History retention";color:colors.foreground;font.pixelSize:15;font.weight:Font.DemiBold}
                RowLayout {spacing:12
                    UI.SpinBox {from:1;to:30;value:monitor.retentionDays;editable:true;onValueModified:monitor.retentionDays=value}
                    Text {text:"days · data remains local, with raw/hourly/daily downsampling";color:colors.muted;font.pixelSize:12;wrapMode:Text.Wrap;Layout.fillWidth:true}
                }
            }
        }
        Rectangle {Layout.fillWidth:true;implicitHeight:210;radius:12;color:colors.panel;border.color:colors.border
            ColumnLayout {anchors.fill:parent;anchors.margins:18;spacing:8
                Text {text:"Desktop notifications & background monitoring";color:colors.foreground;font.pixelSize:15;font.weight:Font.DemiBold}
                UI.CheckBox {text:"Send desktop notifications for new alerts";checked:desktop.notificationsEnabled;enabled:desktop.notificationsAvailable||checked;onToggled:desktop.notificationsEnabled=checked}
                UI.CheckBox {text:"Keep monitoring in the system tray when I close the window";checked:desktop.closeToTray;enabled:desktop.trayAvailable||checked;onToggled:desktop.closeToTray=checked}
                Text {text:desktop.trayAvailable?(desktop.notificationsAvailable?"Tray and notification API available. Delivery depends on OS notification permissions.":"Tray available; desktop messages unsupported."):"System tray unavailable. Closing the window quits normally.";color:colors.muted;wrapMode:Text.Wrap;Layout.fillWidth:true;font.pixelSize:12}
                Text {text:"Use Quit in the toolbar or tray menu to stop monitoring. Background mode only runs while this desktop session is active; no startup service is installed.";color:colors.muted;wrapMode:Text.Wrap;Layout.fillWidth:true;font.pixelSize:11}
            }
        }
        Rectangle {Layout.fillWidth:true;implicitHeight:165;radius:12;color:colors.panel;border.color:colors.border
            ColumnLayout {anchors.fill:parent;anchors.margins:18;spacing:8
                Text {text:"Quiet hours for alerts";color:colors.foreground;font.pixelSize:15;font.weight:Font.DemiBold}
                UI.CheckBox {text:"Mute new banners and desktop notifications during quiet hours";checked:monitor.quietEnabled;onToggled:monitor.quietEnabled=checked}
                RowLayout {spacing:12
                    Text {text:"Start hour";color:colors.muted}
                    UI.SpinBox {from:0;to:23;value:monitor.quietStartHour;editable:true;onValueModified:monitor.quietStartHour=value}
                    Text {text:"End hour";color:colors.muted}
                    UI.SpinBox {from:0;to:23;value:monitor.quietEndHour;editable:true;onValueModified:monitor.quietEndHour=value}
                }
                Text {text:"Local 24-hour time; supports overnight ranges. Equal hours disable muting. Alerts are always stored.";color:colors.muted;font.pixelSize:11;wrapMode:Text.Wrap;Layout.fillWidth:true}
            }
        }
        Rectangle {Layout.fillWidth:true;implicitHeight:150;radius:12;color:colors.panel;border.color:colors.border
            ColumnLayout {anchors.fill:parent;anchors.margins:18;spacing:8
                Text {text:"Export snapshot";color:colors.foreground;font.pixelSize:15;font.weight:Font.DemiBold}
                Text {text:"Choose an absolute local .json or .csv filename. Serials are masked; exports include process data.";color:colors.muted;font.pixelSize:12;Layout.fillWidth:true;wrapMode:Text.Wrap}
                RowLayout {spacing:12
                    UI.TextField {id:exportPath;Layout.fillWidth:true;placeholderText:"/path/to/ssdhealth-report.json";selectByMouse:true}
                    UI.ComboBox {id:exportFormat;model:["JSON", "CSV"];Layout.preferredWidth:100}
                    UI.Button {text:"Export";enabled:exportPath.text.length>0;onClicked:{
                        var ok=exportFormat.currentIndex===0?monitor.exportJson(exportPath.text):monitor.exportCsv(exportPath.text)
                        exportStatus.text=ok?"Exported successfully":"Export failed"
                    }}
                }
                Text {id:exportStatus;text:"";color:colors.accent;font.pixelSize:11}
            }
        }
        Text {text:"Environment & limitations";color:colors.foreground;font.pixelSize:18;font.weight:Font.DemiBold}
        Rectangle {Layout.fillWidth:true;implicitHeight:118;radius:12;color:colors.panel;border.color:colors.border
            Text {anchors.fill:parent;anchors.margins:16;text:monitor.diagnostics+"\nNo cloud telemetry. No privileged helper is installed.";color:colors.muted;font.pixelSize:12;wrapMode:Text.Wrap}
        }
        Text {text:"SMART requires supported hardware/permissions, native NVMe access or optional smartctl. Missing readings are not replaced by health scores. No background daemon is installed.";color:colors.muted;Layout.fillWidth:true;wrapMode:Text.Wrap;font.pixelSize:12}
        Item {implicitHeight:16}
    }
    }
}
