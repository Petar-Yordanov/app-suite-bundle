import QtQuick
import QtQuick.Controls
import "qrc:/SharedUI/controls" as UI
import QtQuick.Layouts
Item {
    id:page
    property var colors
    property string selectedDrive:""
    property int timeWindowHours:24
    readonly property var points:monitor.history.filter(function(p){
        return (selectedDrive===""||p.drive===selectedDrive) && p.time >= Date.now()-page.timeWindowHours*3600000
    })
    ColumnLayout {anchors.fill:parent;spacing:15
        Text {text:"Disk activity history";color:colors.foreground;font.pixelSize:26;font.weight:Font.DemiBold}
        Text {text:"Observed OS-level disk write rate while SSDHealth was running. Retained up to seven days: recent raw samples, hourly and daily averages; bounded storage.";color:colors.muted;font.pixelSize:12;Layout.fillWidth:true;wrapMode:Text.Wrap}
        RowLayout {Layout.fillWidth:true;spacing:12
            UI.ComboBox {id:selector;Layout.preferredWidth:330
                model:[{text:"All discovered drives",value:""}].concat(monitor.drives.map(function(d){return {text:d.model+" ("+d.path+")",value:d.id}}))
                textRole:"text";valueRole:"value"
                onActivated:{page.selectedDrive=currentValue;chart.requestPaint()}
            }
            UI.ComboBox {id:windowSelection;model:["Last hour","Last 6 hours","Last 24 hours","Last 7 days"];currentIndex:2
                onActivated:{page.timeWindowHours=[1,6,24,168][currentIndex];chart.requestPaint()}
            }
        }
        Rectangle {Layout.fillWidth:true;Layout.preferredHeight:320;radius:12;color:colors.panel;border.color:colors.border
            Canvas {id:chart;anchors.fill:parent;anchors.margins:18
                onPaint:{
                    var ctx=getContext("2d");ctx.clearRect(0,0,width,height);
                    var data=page.points;if(data.length<2)return;
                    var minT=Number.MAX_VALUE,maxT=0,maxR=0,groups={};
                    for(var i=0;i<data.length;i++){
                        var item=data[i];minT=Math.min(minT,item.time);maxT=Math.max(maxT,item.time);
                        maxR=Math.max(maxR,item.rate);
                        if(!groups[item.drive])groups[item.drive]=[];
                        groups[item.drive].push(item);
                    }
                    if(maxT<=minT)maxT=minT+1;if(maxR<=0)maxR=1;
                    ctx.strokeStyle=page.colors.border;ctx.lineWidth=1;
                    for(var g=0;g<=4;g++){var y=10+(height-20)*g/4;ctx.beginPath();ctx.moveTo(5,y);ctx.lineTo(width-5,y);ctx.stroke()}
                    var palette=[page.colors.accent,"#e1ac74","#86c79b","#d6a1e4","#f196a3","#80c5c2"];
                    var names=Object.keys(groups).sort();
                    for(var k=0;k<names.length;k++){
                        var points=groups[names[k]].sort(function(a,b){return a.time-b.time});
                        ctx.strokeStyle=palette[k%palette.length];ctx.lineWidth=2;ctx.beginPath();
                        for(var j=0;j<points.length;j++){
                            var px=5+(width-10)*(points[j].time-minT)/(maxT-minT);
                            var py=height-10-(height-20)*points[j].rate/maxR;
                            // Do not join missing raw samples; rollups have coarser spacing.
                            var gapLimit=j===0?0:(points[j].resolution==="daily"||points[j-1].resolution==="daily"?90000000:
                                points[j].resolution==="hourly"||points[j-1].resolution==="hourly"?5400000:300000);
                            if(j===0||points[j].time-points[j-1].time>gapLimit)ctx.moveTo(px,py);
                            else ctx.lineTo(px,py);
                        }
                        ctx.stroke();
                    }
                }
                onWidthChanged:requestPaint()
                onHeightChanged:requestPaint()

            }
            Text {anchors.centerIn:parent;visible:page.points.length<2;text:"No history yet — collect at least two samples.";color:colors.muted;font.pixelSize:14}
        }
        Connections {target:monitor;function onHistoryChanged(){chart.requestPaint()}}
        Text {text:page.points.length+" recorded points in selection · different drive traces use different colors";color:colors.foreground;font.pixelSize:14}
        Text {text:"Samples are downsampled to reduce SSD writes. Gaps and counter resets produce no invented zero readings. Data is local to this user profile.";color:colors.muted;font.pixelSize:12;Layout.fillWidth:true;wrapMode:Text.Wrap}
        Item {Layout.fillHeight:true}
    }
}
