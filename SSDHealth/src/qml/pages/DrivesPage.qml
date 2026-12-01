import QtQuick
import QtQuick.Controls
import "qrc:/SharedUI/controls" as UI
import QtQuick.Layouts
Item {
    id:page
    property var colors
    property string selectedDriveId:""
    readonly property var currentDrive:monitor.drives.length>0?
        (monitor.drives.find(function(d){return d.id===page.selectedDriveId}) || monitor.drives[0]):null
    ColumnLayout {
        anchors.fill:parent;spacing:12
        Text {text:"Drives & health";color:colors.foreground;font.pixelSize:26;font.weight:Font.DemiBold}
        Text {text:"Hardware telemetry is shown only when the provider reports it.";color:colors.muted;font.pixelSize:13}
        RowLayout {Layout.fillWidth:true;Layout.fillHeight:true;spacing:14
            Rectangle {Layout.preferredWidth:290;Layout.fillHeight:true;color:colors.panel;radius:12;border.color:colors.border
                ListView {id:drivelist;anchors.fill:parent;anchors.margins:7;clip:true;spacing:4;model:monitor.drives
                    delegate:Rectangle {required property var modelData;required property int index
                        width:drivelist.width;height:76;radius:8;color:(modelData.id===page.selectedDriveId || (page.selectedDriveId==="" && index===0))?colors.highlight:"transparent"
                        ColumnLayout {anchors.fill:parent;anchors.margins:11;spacing:6
                            Text {text:modelData.model;color:colors.foreground;font.pixelSize:13;font.weight:Font.DemiBold;elide:Text.ElideRight;Layout.fillWidth:true}
                            Text {text:modelData.bus+" · "+modelData.capacity;color:colors.muted;font.pixelSize:11;elide:Text.ElideRight;Layout.fillWidth:true}
                            Text {text:modelData.smartState;color:colors.muted;font.pixelSize:11}
                        }
                        MouseArea {anchors.fill:parent;onClicked:page.selectedDriveId=modelData.id}
                    }
                }
            }
            Rectangle {Layout.fillWidth:true;Layout.fillHeight:true;color:colors.panel;radius:12;border.color:colors.border
                UI.ScrollView {anchors.fill:parent;anchors.margins:18;clip:true
                    ColumnLayout {width:parent.width;spacing:12
                        Text {text:page.currentDrive? page.currentDrive.model:"No drive selected";color:colors.foreground;font.pixelSize:21;font.weight:Font.DemiBold;Layout.fillWidth:true;wrapMode:Text.Wrap}
                        Text {text:page.currentDrive? page.currentDrive.path+" · "+page.currentDrive.bus:"";color:colors.muted;font.pixelSize:12}
                        Repeater {model:page.currentDrive?[{label:"Firmware reported health",value:page.currentDrive.health},
                                {label:"SMART capability",value:page.currentDrive.smartState+" — "+page.currentDrive.smartDetail},
                                {label:"Capacity",value:page.currentDrive.capacity},
                                {label:"Serial (masked)",value:page.currentDrive.serial},
                                {label:"Firmware",value:page.currentDrive.firmware||"Unavailable"},
                                {label:"Temperature",value:page.currentDrive.tempText,metric:page.currentDrive.temperature},
                                {label:"NVMe percentage used",value:page.currentDrive.percentageUsed.available?String(page.currentDrive.percentageUsed.value)+"%":"Unavailable",metric:page.currentDrive.percentageUsed},
                                {label:"NVMe available spare",value:page.currentDrive.availableSpare.available?String(page.currentDrive.availableSpare.value)+"%":"Unavailable",metric:page.currentDrive.availableSpare},
                                {label:"NVMe firmware spare threshold",value:page.currentDrive.availableSpareThreshold.available?String(page.currentDrive.availableSpareThreshold.value)+"%":"Unavailable",metric:page.currentDrive.availableSpareThreshold},
                                {label:"Lifetime host writes (SMART)",value:page.currentDrive.hostWrittenTB,metric:page.currentDrive.hostWritten.available?page.currentDrive.hostWritten:page.currentDrive.hostWrittenExactMetric},
                                {label:"OS write rate (display-smoothed)",value:page.currentDrive.writeRateText,metric:page.currentDrive.writeRateSmoothed},
                                {label:"OS write rate (raw interval)",value:page.currentDrive.writeRate.available?String(page.currentDrive.writeRate.value)+" B/s":"Unavailable",metric:page.currentDrive.writeRate},
                                {label:"OS read rate (raw interval)",value:page.currentDrive.readRateText,metric:page.currentDrive.readRate},
                                {label:"Power-on hours",value:page.currentDrive.powerOn.available?String(page.currentDrive.powerOn.value):"Unavailable",metric:page.currentDrive.powerOn},
                                {label:"NVMe media errors",value:page.currentDrive.mediaErrors.available?String(page.currentDrive.mediaErrors.value):"Unavailable",metric:page.currentDrive.mediaErrors},
                                {label:"Unsafe shutdowns",value:page.currentDrive.unsafeShutdowns.available?String(page.currentDrive.unsafeShutdowns.value):"Unavailable",metric:page.currentDrive.unsafeShutdowns},
                                {label:"NVMe critical warning",value:page.currentDrive.criticalWarning.available?String(page.currentDrive.criticalWarning.value):"Unavailable",metric:page.currentDrive.criticalWarning}]:[]
                            delegate:ColumnLayout {required property var modelData;Layout.fillWidth:true;spacing:3
                                Text {text:modelData.label;color:colors.muted;font.pixelSize:11}
                                Text {text:modelData.value;color:colors.foreground;font.pixelSize:14;wrapMode:Text.Wrap;Layout.fillWidth:true}
                                Text {visible:!!modelData.metric && modelData.metric.available;
                                    text:modelData.metric ? ("Source: "+modelData.metric.source+" · "+modelData.metric.observed+(modelData.metric.note ? " · "+modelData.metric.note : "")) : "";
                                    color:colors.muted;font.pixelSize:10;wrapMode:Text.Wrap;Layout.fillWidth:true}
                                Rectangle {height:1;Layout.fillWidth:true;color:colors.border}
                            }
                        }
                        Text {text:"Partitions / volumes";color:colors.foreground;font.pixelSize:16;font.weight:Font.DemiBold}
                        Repeater {model:page.currentDrive?page.currentDrive.volumes:[]
                            delegate:Text {required property var modelData;text:modelData.device+"  →  "+modelData.mount;color:colors.muted;font.pixelSize:12;Layout.fillWidth:true;wrapMode:Text.Wrap}
                        }
                        Text {visible:!!page.currentDrive&&page.currentDrive.volumes.length===0;text:"Topology mapping unavailable or no mounted volumes.";color:colors.muted;font.pixelSize:12}
                        Text {visible:!!page.currentDrive&&page.currentDrive.smartError!=="";text:page.currentDrive?page.currentDrive.smartError:"";color:colors.warning;font.pixelSize:12;wrapMode:Text.Wrap;Layout.fillWidth:true}
                        Text {text:"SMART and OS-write readings have different provenance. An NVMe used percentage is not an estimated calendar lifetime.";color:colors.muted;font.pixelSize:11;wrapMode:Text.Wrap;Layout.fillWidth:true}
                    }
                }
            }
        }
    }
}
