#include "controller.hpp"
#include "desktop_policy.hpp"
#include "health.hpp"
#include <QStandardPaths>
#include <QDir>
#include <QSettings>
#include <QThreadPool>
#include <QPointer>
#include <QMetaObject>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QSaveFile>
#include <QStringList>
#include <QTextStream>
#include <QTime>
#include <QDebug>
#include <type_traits>
#include <algorithm>
namespace {
QString bytes(ssd::U64 n){
    double v=double(n);QStringList units={"B","KiB","MiB","GiB","TiB","PiB"};int i=0;
    while(v>=1024.0&&i<units.size()-1){v/=1024.0;++i;}
    return QString::number(v,'f',i==0?0:1)+" "+units[i];
}
QString rate(double v){if(v<0)return "Unavailable";return bytes(static_cast<ssd::U64>(v))+"/s";}
QString measuredTime(ssd::TimePoint at){
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(at.time_since_epoch()).count();
    return QDateTime::fromMSecsSinceEpoch(ms).toString(Qt::ISODate);
}
template<typename T> QVariantMap metric(const ssd::DriveMetric<T>& m){
    QVariantMap out;out["available"]=m.value.has_value();
    if constexpr (std::is_integral_v<T>) out["value"]=m.value?QVariant(QString::number(static_cast<qulonglong>(*m.value))):QVariant{};
    else out["value"]=m.value?QVariant::fromValue(*m.value):QVariant{};
    out["source"]=QString::fromStdString(m.source);out["observed"]=m.value?measuredTime(m.observed):"";
    out["note"]=QString::fromStdString(m.note);return out;
}
QString state(const ssd::CapabilityStatus& cap){
    switch(cap.state){case ssd::CapabilityStatus::Supported:return "Available";
        case ssd::CapabilityStatus::PermissionDenied:return "Permission denied";
        case ssd::CapabilityStatus::TemporarilyUnavailable:return "Unavailable";
        default:return "Unsupported";}
}
}
Controller::Controller(QObject* parent):QObject(parent){
    QSettings s("SSDHealth","SSDHealth");interval_=std::clamp(s.value("intervalMs",4000).toInt(),1000,60000);
    darkTheme_=s.value("darkTheme",true).toBool();
    groupIoEnabled_=s.value("groupIoEnabled",false).toBool();
    if(groupIoEnabled_)groupIoStatus_="Waiting for sample";
    retentionDays_=std::clamp(s.value("retentionDays",7).toInt(),1,30);
    quietHours_.enabled=s.value("quietEnabled",false).toBool();
    quietHours_.startMinute=std::clamp(s.value("quietStartHour",22).toInt(),0,23)*60;
    quietHours_.endMinute=std::clamp(s.value("quietEndHour",8).toInt(),0,23)*60;
    auto dir=qEnvironmentVariable("SSDHEALTH_DATA_DIR");
    if(dir.isEmpty())dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if(dir.isEmpty())dir=QDir::homePath()+"/.ssdhealth";
#ifdef _WIN32
    monitor_=std::make_shared<ssd::Monitor>(std::filesystem::path(dir.toStdWString()));
#else
    monitor_=std::make_shared<ssd::Monitor>(std::filesystem::path(dir.toStdString()));
#endif
    monitor_->setHistoryRetentionDays(retentionDays_);
    alertSettings_.temperatureC=s.value("alertTemperatureC",70).toInt();
    alertSettings_.sparePercent=s.value("alertSparePercent",10).toInt();
    alertSettings_.writeRateMiB=s.value("alertWriteMiB",0).toInt();
    applyAlertSettings();
    timer_.setInterval(interval_);connect(&timer_,&QTimer::timeout,this,[this]{sample(false);});
    timer_.start();QTimer::singleShot(0,this,[this]{sample(true);});
}
Controller::~Controller(){
    timer_.stop();pool_.waitForDone();
    try{monitor_->flush();}catch(const std::exception& e){qWarning()<<"Unable to flush history:"<<e.what();}
}
void Controller::setRetentionDays(int days){
    days=std::clamp(days,1,30);
    if(days==retentionDays_)return;
    retentionDays_=days;
    monitor_->setHistoryRetentionDays(days);
    QSettings("SSDHealth","SSDHealth").setValue("retentionDays",days);
    emit retentionDaysChanged();
}
void Controller::saveQuietHours(){
    QSettings s("SSDHealth","SSDHealth");
    s.setValue("quietEnabled",quietHours_.enabled);
    s.setValue("quietStartHour",quietHours_.startMinute/60);
    s.setValue("quietEndHour",quietHours_.endMinute/60);
    emit quietHoursChanged();
}
void Controller::setQuietEnabled(bool enabled){
    if(quietHours_.enabled==enabled)return;
    quietHours_.enabled=enabled;saveQuietHours();
}
void Controller::setQuietStartHour(int hour){
    hour=std::clamp(hour,0,23);
    if(quietHours_.startMinute==hour*60)return;
    quietHours_.startMinute=hour*60;saveQuietHours();
}
void Controller::setQuietEndHour(int hour){
    hour=std::clamp(hour,0,23);
    if(quietHours_.endMinute==hour*60)return;
    quietHours_.endMinute=hour*60;saveQuietHours();
}
void Controller::dismissAlertBanner(){
    if(alertBanner_.isEmpty())return;
    alertBanner_.clear();emit alertBannerChanged();
}
void Controller::setDarkTheme(bool value){
    if(value==darkTheme_)return;
    darkTheme_=value;
    QSettings("SSDHealth","SSDHealth").setValue("darkTheme",value);
    emit darkThemeChanged();
}
void Controller::setIntervalMs(int value){
    value=std::clamp(value,1000,60000);if(value==interval_)return;
    interval_=value;timer_.setInterval(value);QSettings("SSDHealth","SSDHealth").setValue("intervalMs",value);emit intervalMsChanged();
}
void Controller::applyAlertSettings(){
    alertSettings_.temperatureC=std::clamp(alertSettings_.temperatureC,35,100);
    alertSettings_.sparePercent=std::clamp(alertSettings_.sparePercent,1,100);
    alertSettings_.writeRateMiB=std::clamp(alertSettings_.writeRateMiB,0,100000);
    monitor_->setAlertSettings(alertSettings_);
    QSettings s("SSDHealth","SSDHealth");
    s.setValue("alertTemperatureC",alertSettings_.temperatureC);
    s.setValue("alertSparePercent",alertSettings_.sparePercent);
    s.setValue("alertWriteMiB",alertSettings_.writeRateMiB);
    emit alertSettingsChanged();
}
void Controller::setAlertTempC(int v){if(v==alertSettings_.temperatureC)return;alertSettings_.temperatureC=v;applyAlertSettings();}
void Controller::setAlertSparePercent(int v){if(v==alertSettings_.sparePercent)return;alertSettings_.sparePercent=v;applyAlertSettings();}
void Controller::setAlertWriteMiB(int v){if(v==alertSettings_.writeRateMiB)return;alertSettings_.writeRateMiB=v;applyAlertSettings();}
void Controller::refresh(){sample(true);}
void Controller::setPaused(bool value){
    if(paused_==value)return;
    paused_=value;resetBeforeNextSample_=true;
    if(paused_)timer_.stop();else {timer_.start();sample(true);}
    emit pausedChanged();
}
void Controller::clearError(){error_.clear();emit errorChanged();}
void Controller::setGroupIoEnabled(bool value){
    if(groupIoEnabled_==value)return;
    groupIoEnabled_=value;++groupIoGeneration_;groupIo_.clear();resetBeforeNextSample_=true;
    groupIoStatus_=value?"Waiting for next sample (Refresh when paused)":"Disabled";
    QSettings("SSDHealth","SSDHealth").setValue("groupIoEnabled",value);
    emit groupIoEnabledChanged();emit groupIoChanged();
}
void Controller::sample(bool full){
    if(busy_.exchange(true))return;emit busyChanged();
    const bool reset=resetBeforeNextSample_||paused_;
    resetBeforeNextSample_=false;
    auto monitor=monitor_;QPointer<Controller> guard(this);
    const auto groupGeneration=groupIoGeneration_;const bool groups=groupIoEnabled_;
    pool_.start([guard,monitor,full,reset,groupGeneration,groups]{
        try{
            if(reset)monitor->resetSamplingBaselines();
            monitor->setGroupIoEnabled(groups);
            auto result=monitor->collect(full);
            if(!guard)return;
            QMetaObject::invokeMethod(guard,[guard,result=std::move(result),groupGeneration]()mutable{
                if(!guard)return;
                if(guard->groupIoGeneration_==groupGeneration&&guard->groupIoEnabled_){
                    guard->groupIo_.clear();
                    guard->groupIoStatus_=state(result.groupIo.capability)+": "+QString::fromStdString(result.groupIo.capability.detail);
                    for(const auto& g:result.groupIo.rows)guard->groupIo_<<QVariantMap{
                        {"group",QString::fromStdString(g.group)},{"device",QString::fromStdString(g.device)},
                        {"deviceName",QString::fromStdString(g.deviceName)},
                        {"readBytes",QString::number(g.readBytes)},{"writeBytes",QString::number(g.writeBytes)},
                        {"written",bytes(g.writeBytes)},{"readRate",g.readRate?QVariant(*g.readRate):QVariant{}},
                        {"writeRate",g.writeRate?QVariant(*g.writeRate):QVariant{}},
                        {"writeRateText",g.writeRate?rate(*g.writeRate):"Unavailable"}};
                    emit guard->groupIoChanged();
                }
                guard->onSnapshot(std::move(result));
            },Qt::QueuedConnection);
        }catch(const std::exception& e){
            auto error=QString::fromUtf8(e.what());if(!guard)return;
            QMetaObject::invokeMethod(guard,[guard,error]{if(!guard)return;
                guard->error_=error;emit guard->errorChanged();guard->busy_=false;emit guard->busyChanged();},Qt::QueuedConnection);
        }
    });
}
void Controller::onSnapshot(ssd::Snapshot data){
    // Only genuinely new alerts are presented, including first-sample alerts;
    // stored history is never replayed. Quiet hours affect presentation only.
    const auto local=QTime::currentTime();
    if(auto notice=ssd::presentAlerts(data.newAlerts,quietHours_,local.hour()*60+local.minute())){
        const auto title=QString::fromStdString(notice->title),message=QString::fromStdString(notice->message);
        alertBanner_=title+" — "+message;emit alertBannerChanged();
        emit newAlertPresentation(title,message,notice->critical);
    }
    QVariantList drives,processes,history,alerts;
    for(const auto& d:data.drives){
        QVariantMap x;
        x["id"]=QString::fromStdString(d.id.stable);x["path"]=QString::fromStdString(d.path);
        x["model"]=QString::fromStdString(d.model);x["serial"]=QString::fromStdString(ssd::maskSerial(d.serial));
        x["firmware"]=QString::fromStdString(d.firmware);x["bus"]=QString::fromStdString(d.bus);
        x["capacity"]=bytes(d.capacityBytes);x["physical"]=d.physical;
        x["health"]=QString::fromStdString(d.manufacturerState);
        x["smartState"]=state(d.smartCapability);x["smartDetail"]=QString::fromStdString(d.smartCapability.detail);
        x["smartError"]=QString::fromStdString(d.smartError);
        x["temperature"]=metric(d.temperatureC);x["percentageUsed"]=metric(d.percentageUsed);
        x["availableSpare"]=metric(d.availableSparePercent);
        x["availableSpareThreshold"]=metric(d.availableSpareThresholdPercent);x["hostWritten"]=metric(d.hostBytesWritten);
        x["hostWrittenExactBytes"]=QString::fromStdString(d.hostWrittenExactBytes.value.value_or(
            d.hostBytesWritten.value?std::to_string(*d.hostBytesWritten.value):""));
        QVariantMap bigWritten;bigWritten["available"]=d.hostWrittenExactBytes.available();
        bigWritten["source"]=QString::fromStdString(d.hostWrittenExactBytes.source);
        bigWritten["observed"]=d.hostWrittenExactBytes.available()?measuredTime(d.hostWrittenExactBytes.observed):"";
        bigWritten["note"]=QString::fromStdString(d.hostWrittenExactBytes.note);
        x["hostWrittenExactMetric"]=bigWritten;
        x["hostRead"]=metric(d.hostBytesRead);x["powerOn"]=metric(d.powerOnHours);
        x["mediaErrors"]=metric(d.mediaErrors);x["unsafeShutdowns"]=metric(d.unsafeShutdowns);
        x["criticalWarning"]=metric(d.criticalWarning);x["osWriteBytes"]=metric(d.diskWriteBytes);
        x["writeRate"]=metric(d.diskWriteRate);
        x["readRate"]=metric(d.diskReadRate);
        x["writeRateSmoothed"]=metric(d.diskWriteRateSmoothed);
        x["readRateText"]=d.diskReadRate.value?rate(*d.diskReadRate.value):"Waiting / unavailable";
        x["writeRateText"]=d.diskWriteRateSmoothed.value?(rate(*d.diskWriteRateSmoothed.value)+" · smoothed"):
            (d.diskWriteRate.value?rate(*d.diskWriteRate.value):"Waiting / unavailable");
        x["writeRateRaw"]=d.diskWriteRate.value?QVariant::fromValue(*d.diskWriteRate.value):QVariant{};
        x["hostWrittenText"]=d.hostBytesWritten.value?bytes(*d.hostBytesWritten.value):
            (d.hostWrittenExactBytes.value?QString::fromStdString(*d.hostWrittenExactBytes.value)+" B (exact)":"Unavailable");
        x["hostWrittenTB"]=d.hostBytesWritten.value?QString::number(double(*d.hostBytesWritten.value)/1000000000000.0,'f',3)+" TB":
            (d.hostWrittenExactBytes.value?QString::fromStdString(*d.hostWrittenExactBytes.value)+" B":"Unavailable");
        x["tempText"]=d.temperatureC.value?QString::number(*d.temperatureC.value,'f',0)+" °C":"Unavailable";
        QVariantList volumes;for(const auto& v:d.volumes)volumes<<QVariantMap{{"device",QString::fromStdString(v.device)},{"mount",QString::fromStdString(v.mount)},{"filesystem",QString::fromStdString(v.filesystem)}};
        x["volumes"]=volumes;drives<<x;
    }
    for(const auto& p:data.processes){
        QStringList services;for(const auto& name:p.serviceNames)services<<QString::fromStdString(name);
        processes<<QVariantMap{
        {"pid",qulonglong(p.id.pid)},{"identity",QString::number(p.id.startToken)},
        {"parent",qulonglong(p.parentPid)},{"name",QString::fromStdString(p.name)},
        {"executable",QString::fromStdString(p.executable)},
        {"services",services.join(", ")},{"serviceSource",QString::fromStdString(p.serviceSource)},
        {"observedWritten",bytes(p.observedWriteBytes)},{"observedWrittenRaw",double(p.observedWriteBytes)},
        {"observedWrittenBytesExact",QString::number(p.observedWriteBytes)},
        {"read",bytes(p.readBytes)},{"written",bytes(p.writeBytes)},
        {"readBytesExact",QString::number(p.readBytes)}, {"writtenBytesExact",QString::number(p.writeBytes)},
        {"writeRate",p.writeRate},{"writeRateText",p.writeRateAvailable?rate(p.writeRate):"Waiting for second sample"},
        {"treeWriteRate",p.treeWriteRate},{"treeWriteRateText",p.treeWriteRateAvailable?rate(p.treeWriteRate):"Partial / unavailable"},
        {"treeWritten",bytes(p.treeWriteBytes)},{"treeWrittenRaw",double(p.treeWriteBytes)},
        {"treeProcessCount",p.treeProcessCount},
        {"writtenRaw",double(p.writeBytes)},{"note",QString::fromStdString(p.explanation)}};}
    // QML chart only needs recent points and elapsed epoch time; no fake zero samples.
    for(const auto& h:data.history)history<<QVariantMap{{"drive",QString::fromStdString(h.driveId)},
        {"time",double(std::chrono::duration_cast<std::chrono::milliseconds>(h.time.time_since_epoch()).count())},
        {"rate",h.writeBytesPerSecond},{"resolution",QString::fromStdString(h.resolution)}};
    for(const auto& a:data.alerts)alerts<<QVariantMap{
        {"device",QString::fromStdString(a.device)},{"title",QString::fromStdString(a.title)},
        {"severity",QString::fromStdString(a.severity)},{"detail",QString::fromStdString(a.detail)},
        {"time",measuredTime(a.observed)}};
    drives_=std::move(drives);processes_=std::move(processes);history_=std::move(history);alerts_=std::move(alerts);
    diagnostics_=QString::fromStdString(data.diagnostics);unreadable_=int(data.unreadableProcesses);
    emit drivesChanged();emit processesChanged();emit historyChanged();emit alertsChanged();emit diagnosticsChanged();
    busy_=false;emit busyChanged();
}
bool Controller::exportJson(const QString& url){
    auto local=QUrl(url).isLocalFile()?QUrl(url).toLocalFile():url;
    if(local.isEmpty()){error_="Choose a filename";emit errorChanged();return false;}
    QJsonObject root;
    root["notice"]="Device serials masked. Process bytes are logical/OS I/O, not NAND wear.";
    root["exportedAt"]=QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    root["drives"]=QJsonArray::fromVariantList(drives_);
    root["processes"]=QJsonArray::fromVariantList(processes_);
    root["groupIo"]=QJsonObject{{"status",groupIoStatus_},{"rows",QJsonArray::fromVariantList(groupIo_)}};
    root["alerts"]=QJsonArray::fromVariantList(alerts_);
    QSaveFile f(local);if(!f.open(QIODevice::WriteOnly)){
        error_="Cannot write export file: "+f.errorString();emit errorChanged();return false;
    }
    auto b=QJsonDocument(root).toJson();if(f.write(b)!=b.size()){
        error_="Incomplete export: "+f.errorString();emit errorChanged();return false;
    }
    if(!f.commit()){error_="Cannot finish export: "+f.errorString();emit errorChanged();return false;}
    return true;
}

namespace {
// Defend against spreadsheet formula injection in a user-opened CSV file.
QString csvEscape(QString value){
    const auto nonSpace=value.trimmed();
    if(!nonSpace.isEmpty() && QStringLiteral("=+-@\t\r").contains(nonSpace.at(0)))
        value.prepend(QLatin1Char('\''));
    value.replace(QLatin1Char('"'),QStringLiteral("\"\""));
    return QStringLiteral("\"")+value+QStringLiteral("\"");
}
}
bool Controller::exportCsv(const QString& url){
    const auto local=QUrl(url).isLocalFile()?QUrl(url).toLocalFile():url;
    if(local.isEmpty()){error_="Choose a filename";emit errorChanged();return false;}
    QString data;
    QTextStream stream(&data);
    stream<<"record_type,identity,name,protocol_or_parent,health_or_state,source,os_write_rate_bps,host_written_bytes,process_written_bytes,executable,note,services,service_source,observed_process_written_bytes,group_read_bytes,group_write_bytes\n";
    for(const auto& var:drives_){
        const auto d=var.toMap();
        const auto rate=d.value("writeRate").toMap();
        const QStringList fields={"drive",d.value("id").toString(),d.value("model").toString(),
            d.value("bus").toString(),d.value("health").toString(),d.value("smartState").toString(),
            rate.value("available").toBool()?QString::number(d.value("writeRateRaw").toDouble(),'f',3):"",
            d.value("hostWrittenExactBytes").toString(),"","",d.value("smartDetail").toString(),"","","","",""};
        QStringList escaped;for(const auto& f:fields)escaped<<csvEscape(f);
        stream<<escaped.join(',')<<'\n';
    }
    for(const auto& var:processes_){
        const auto p=var.toMap();
        const QStringList fields={"process",p.value("pid").toString()+":"+p.value("identity").toString(),
            p.value("name").toString(),p.value("parent").toString(),"Observed OS I/O","process I/O",
            p.value("writeRateText").toString().contains("Waiting")?"":QString::number(p.value("writeRate").toDouble(),'f',3),
            "",p.value("writtenBytesExact").toString(),p.value("executable").toString(),p.value("note").toString(),
            p.value("services").toString(),p.value("serviceSource").toString(),p.value("observedWrittenBytesExact").toString(),"",""};
        QStringList escaped;for(const auto& f:fields)escaped<<csvEscape(f);
        stream<<escaped.join(',')<<'\n';
    }
    for(const auto& var:groupIo_){
        const auto g=var.toMap();const auto raw=g.value("writeRate");
        const QStringList fields={"group_io",g.value("group").toString(),g.value("deviceName").toString(),
            g.value("device").toString(),groupIoStatus_,"Linux cgroup v2 io.stat",
            raw.isValid()&&!raw.isNull()?QString::number(raw.toDouble(),'f',3):"",
            "","","","Hierarchical counters may overlap; not NAND wear","","","",
            g.value("readBytes").toString(),g.value("writeBytes").toString()};
        QStringList escaped;for(const auto& f:fields)escaped<<csvEscape(f);
        stream<<escaped.join(',')<<'\n';
    }
    QSaveFile file(local);
    if(!file.open(QIODevice::WriteOnly)){error_="Cannot write export file: "+file.errorString();emit errorChanged();return false;}
    const auto bytes=data.toUtf8();
    if(file.write(bytes)!=bytes.size()||!file.commit()){
        error_="Could not finish CSV export: "+file.errorString();emit errorChanged();return false;
    }
    return true;
}
