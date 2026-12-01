import QtQuick
import QtQuick.Controls
import "qrc:/SharedUI/controls" as UI
import QtQuick.Layouts
Item {
    id:page
    property var colors
    ColumnLayout {anchors.fill:parent;spacing:12
        Text {text:"Processes & services";color:colors.foreground;font.pixelSize:26;font.weight:Font.DemiBold}
        UI.ComboBox {id:view;model:["Processes","Service-device I/O"];Layout.preferredWidth:220}
        Text {visible:view.currentIndex===0;text:"Observed logical/storage I/O. Process counters reset when a PID and its start identity change.";color:colors.muted;font.pixelSize:12;wrapMode:Text.Wrap;Layout.fillWidth:true}
        RowLayout {visible:view.currentIndex===0;Layout.fillWidth:true;spacing:12
            UI.TextField {id:query;Layout.fillWidth:true;placeholderText:"Name, PID, service or executable";selectByMouse:true}
            UI.CheckBox {id:servicesOnly;text:"Services only"}
            UI.ComboBox {id:sort;model:["Write rate","Lifetime writes","Observed writes","Process tree rate","Name"];Layout.preferredWidth:160}
        }
        Rectangle {visible:view.currentIndex===0;Layout.fillWidth:true;height:39;color:colors.highlight;radius:8
            RowLayout {anchors.fill:parent;anchors.leftMargin:14;anchors.rightMargin:14
                Text {text:"PROCESS";color:colors.muted;font.pixelSize:11;Layout.fillWidth:true}
                Text {text:"WRITE RATE";color:colors.muted;font.pixelSize:11;Layout.preferredWidth:110}
                Text {text:"WRITTEN SINCE START";color:colors.muted;font.pixelSize:11;Layout.preferredWidth:110}
                Text {text:"OBSERVED WRITES";color:colors.muted;font.pixelSize:11;Layout.preferredWidth:110}
            }
        }
        ListView {id:list;visible:view.currentIndex===0;Layout.fillWidth:true;Layout.fillHeight:true;clip:true;spacing:4
            model:{var term=query.text.toLowerCase();var found=monitor.processes.filter(function(p){return (!servicesOnly.checked||p.services!=="")&&(p.name.toLowerCase().indexOf(term)>=0||String(p.pid).indexOf(term)>=0||p.executable.toLowerCase().indexOf(term)>=0||p.services.toLowerCase().indexOf(term)>=0)});
                found.sort(function(a,b){return sort.currentIndex===4?a.name.localeCompare(b.name):sort.currentIndex===3?b.treeWriteRate-a.treeWriteRate:sort.currentIndex===2?b.observedWrittenRaw-a.observedWrittenRaw:sort.currentIndex===1?b.writtenRaw-a.writtenRaw:b.writeRate-a.writeRate;});return found;}
            delegate:Rectangle {required property var modelData;width:list.width;height:68;radius:7;color:colors.panel
                RowLayout {anchors.fill:parent;anchors.leftMargin:14;anchors.rightMargin:14
                    ColumnLayout {Layout.fillWidth:true;spacing:2
                        Text {text:modelData.name+" · PID "+modelData.pid;color:colors.foreground;font.pixelSize:13;elide:Text.ElideRight;Layout.fillWidth:true}
                        Text {text:modelData.treeProcessCount>1?("Tree: "+modelData.treeProcessCount+" processes · "+modelData.treeWriteRateText+" · "+modelData.treeWritten+" total"):modelData.executable;visible:text!=="";color:colors.muted;font.pixelSize:10;elide:Text.ElideMiddle;Layout.fillWidth:true}
                        Text {text:modelData.services!==""?"Services: "+modelData.services:"";visible:text!=="";color:colors.muted;font.pixelSize:10;elide:Text.ElideRight;Layout.fillWidth:true;Accessible.name:text+". "+modelData.serviceSource}
                    }
                    Text {text:modelData.writeRateText;color:colors.accent;font.pixelSize:12;Layout.preferredWidth:110}
                    Text {text:modelData.written;color:colors.foreground;font.pixelSize:12;Layout.preferredWidth:110}
                    Text {text:modelData.observedWritten;color:colors.foreground;font.pixelSize:12;Layout.preferredWidth:110}
                }
            }
        }
        Text {visible:view.currentIndex===0;text:monitor.unreadable+" processes not readable (permissions or already exited). Observed writes count valid sampled deltas for live processes only; gaps and pauses are excluded. Service names identify host membership, not per-service I/O. Short-lived or inaccessible processes may be unobserved.";color:colors.muted;font.pixelSize:11;wrapMode:Text.Wrap;Layout.fillWidth:true}
        UI.CheckBox {visible:view.currentIndex===1;text:"Enable Linux service-device accounting";checked:monitor.groupIoEnabled;onClicked:monitor.groupIoEnabled=checked}
        Text {visible:view.currentIndex===1;text:monitor.groupIoStatus;color:colors.muted;wrapMode:Text.Wrap;Layout.fillWidth:true}
        Text {visible:view.currentIndex===1;text:"Cgroup block-device counters, not NAND wear. Nested service groups may overlap; do not sum rows. Device may be virtual or mapped. Results are snapshot-only.";color:colors.muted;wrapMode:Text.Wrap;Layout.fillWidth:true}
        ListView {id:groups;visible:view.currentIndex===1;Layout.fillWidth:true;Layout.fillHeight:true;clip:true;spacing:4;model:monitor.groupIo
            delegate:Rectangle {required property var modelData;width:groups.width;height:60;radius:7;color:colors.panel
                RowLayout {anchors.fill:parent;anchors.margins:12
                    ColumnLayout {Layout.fillWidth:true;spacing:3
                        Text {text:modelData.group;color:colors.foreground;elide:Text.ElideMiddle;Layout.fillWidth:true;font.pixelSize:13}
                        Text {text:modelData.device+" "+modelData.deviceName;color:colors.muted;font.pixelSize:11;Layout.fillWidth:true}
                    }
                    Text {text:modelData.writeRateText;color:colors.accent;Layout.preferredWidth:120}
                    Text {text:modelData.written+" total";color:colors.foreground;Layout.preferredWidth:140}
                }
            }
        }
    }
}
