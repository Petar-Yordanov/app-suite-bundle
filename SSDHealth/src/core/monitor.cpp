#include "monitor.hpp"
#include "health.hpp"
#include "tool.hpp"
#include "process_tree.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cctype>
#include <iomanip>
#include <locale>
#include <unordered_set>
#include <stdexcept>
namespace ssd {
namespace {
std::string safeId(std::string v){for(auto& c:v)if(c=='\t'||c=='\n'||c=='\r')c='_';return v;}
// Locale-independent full-string double parse. Apple libc++ has no
// floating-point std::from_chars, so use a classic-locale stream instead and
// keep from_chars' rules: no leading whitespace, whole field consumed.
bool parseDouble(const std::string& s,double& out){
    if(s.empty()||std::isspace(static_cast<unsigned char>(s.front())))return false;
    std::istringstream in(s);in.imbue(std::locale::classic());
    double v=0;in>>std::noskipws>>v;
    if(in.fail()||in.peek()!=std::char_traits<char>::eof())return false;
    out=v;return true;
}
}
BoundedHistory::BoundedHistory(std::filesystem::path p):path_(std::move(p)){
    std::ifstream f(path_);std::string line;
    while(std::getline(f,line)){
        if(line.size()>4096)continue;
        std::istringstream in(line);std::string ms,id,rate;
        if(!std::getline(in,ms,'\t')||!std::getline(in,id,'\t')||!std::getline(in,rate,'\t'))continue;
        std::int64_t stamp=0;double r=0;
        auto [end,err]=std::from_chars(ms.data(),ms.data()+ms.size(),stamp);
        const bool rateOk=parseDouble(rate,r);
        if(err!=std::errc{}||end!=ms.data()+ms.size()||!rateOk||!std::isfinite(r)||r<0)continue;
        entries_.push_back({TimePoint(std::chrono::milliseconds(stamp)),id,r});
    }
    prune();
}
void BoundedHistory::prune(){
    const auto cutoff=Clock::now()-std::chrono::hours(24*7);
    entries_.erase(std::remove_if(entries_.begin(),entries_.end(),[&](const auto& p){return p.time<cutoff;}),entries_.end());
    if(entries_.size()>4000)entries_.erase(entries_.begin(),entries_.end()-4000);
}
void BoundedHistory::append(const HistoryPoint& p){if(!std::isfinite(p.writeBytesPerSecond)||p.writeBytesPerSecond<0)return;entries_.push_back(p);prune();dirty_=true;}
std::vector<HistoryPoint> BoundedHistory::list() const{return entries_;}
void BoundedHistory::flush(){
    if(!dirty_)return;
    std::error_code ec;std::filesystem::create_directories(path_.parent_path(),ec);
    if(ec)return;
    const auto tmp=path_.string()+".tmp";
    {
        std::ofstream f(tmp,std::ios::trunc|std::ios::binary);if(!f)return;
        f<<std::setprecision(15);
        for(const auto& p:entries_)f<<std::chrono::duration_cast<std::chrono::milliseconds>(p.time.time_since_epoch()).count()<<'\t'<<safeId(p.driveId)<<'\t'<<p.writeBytesPerSecond<<'\n';
        f.flush();if(!f.good())return;
    }
#ifdef _WIN32
    std::filesystem::remove(path_,ec);
#endif
    std::filesystem::rename(tmp,path_,ec);if(!ec)dirty_=false;
}
void ThresholdAlerts::restore(const std::vector<Alert>& recent){
    for(const auto& a:recent)if(a.observed>lastEmitted_[a.key])lastEmitted_[a.key]=a.observed;
}
std::vector<Alert> ThresholdAlerts::evaluate(const std::vector<PhysicalDrive>& drives,TimePoint now){
    std::vector<Alert> result;
    auto maybe=[&](const PhysicalDrive& d,std::string code,std::string name,std::string explanation,std::string severity){
        auto key=d.id.stable+"/"+code;
        auto it=lastEmitted_.find(key);
        if(it!=lastEmitted_.end() && now-it->second<std::chrono::minutes(30))return;
        lastEmitted_[key]=now;result.push_back({key,d.model.empty()?d.path:d.model,std::move(name),std::move(explanation),std::move(severity),now});
    };
    for(const auto& d:drives){
        if(d.criticalWarning.value&&*d.criticalWarning.value)maybe(d,"nvme-critical","NVMe critical warning","Device reported a nonzero critical warning bitmask","critical");
        if(d.manufacturerState=="FAILED")maybe(d,"smart-failed","SMART self-assessment failed","Drive firmware reports failure","critical");
        if(d.availableSparePercent.value){
            const auto threshold=d.availableSpareThresholdPercent.value.value_or(U64(settings_.sparePercent));
            if(*d.availableSparePercent.value<=threshold)maybe(d,"spare","Low NVMe available spare",
                d.availableSpareThresholdPercent.value?"Below device-reported spare threshold":"At or below configured application spare threshold (not firmware threshold)","warning");
        }
        if(d.temperatureC.value&&*d.temperatureC.value>=settings_.temperatureC)
            maybe(d,"hot","High SSD temperature","Above configured temperature threshold (Celsius)","warning");
        if(settings_.writeRateMiB>0&&d.diskWriteRate.value&&*d.diskWriteRate.value>=double(settings_.writeRateMiB)*1024*1024)
            maybe(d,"write-rate","Elevated OS disk write rate","Rate exceeded the configured MiB/s threshold; this is not NAND wear","warning");
        if(d.mediaErrors.value&&*d.mediaErrors.value>0)maybe(d,"media","NVMe media errors reported","Nonzero lifetime media errors; examine trend","warning");
    }
    return result;
}
Monitor::Monitor(std::filesystem::path location)
    :collectorLock_(location),backend_(makePlatformBackend()),history_(std::make_unique<SqliteHistory>(location/"history.sqlite3")),smartctl_(findExecutable("smartctl")){
    // One-time import from the previous TSV format. Its file stays intact until
    // a successful transaction commits, so interruption cannot silently lose data.
    auto oldFile=location/"history.tsv";
    auto marker=location/"history.tsv.migrated";
    if(std::filesystem::exists(oldFile)&&!std::filesystem::exists(marker)){
        BoundedHistory old(oldFile);
        for(const auto& row:old.list())history_->append(row);
        history_->flush();
        std::error_code ec;std::filesystem::rename(oldFile,marker,ec);
        if(ec)throw std::runtime_error("SQLite migration succeeded but legacy TSV could not be renamed: "+ec.message());
    }
    recentAlerts_=history_->recentAlerts();
    alerts_.restore(recentAlerts_);
}
void Monitor::flush(){std::lock_guard guard(operationMutex_);history_->flush();}
void Monitor::resetSamplingBaselines(){
    std::lock_guard guard(operationMutex_);
    previousDisk_.clear();smoothedDiskWrite_.clear();processActivity_.resetBaselines();groupIoActivity_.reset();
}
void Monitor::setGroupIoEnabled(bool enabled){std::lock_guard guard(operationMutex_);if(groupIoEnabled_!=enabled){groupIoEnabled_=enabled;groupIoActivity_.reset();}}
void Monitor::setHistoryRetentionDays(int days){
    std::lock_guard guard(operationMutex_);history_->setRetentionDays(days);
}
void Monitor::setAlertSettings(AlertSettings settings){
    std::lock_guard guard(operationMutex_);
    settings.temperatureC=std::clamp(settings.temperatureC,35,100);
    settings.sparePercent=std::clamp(settings.sparePercent,1,100);
    settings.writeRateMiB=std::clamp(settings.writeRateMiB,0,100000);
    alerts_.configure(settings);
}
Snapshot Monitor::collect(bool manualHealthRefresh){
    std::lock_guard guard(operationMutex_);
    Snapshot s;s.observed=Clock::now();auto tick=std::chrono::steady_clock::now();
    s.drives=backend_->enumerate();
    bool refresh=manualHealthRefresh||lastHealthRefresh_==std::chrono::steady_clock::time_point{}||tick-lastHealthRefresh_>std::chrono::seconds(90);
    if(refresh)lastHealthRefresh_=tick;
    s.diagnostics=backend_->platformDiagnostics()+"\nsmartctl: "+(smartctl_.empty()?"not installed":"found (optional)")+"\nhistory: SQLite schema "+history_->schemaVersion();
    std::unordered_set<std::string> seen;
    for(auto& d:s.drives){
        seen.insert(d.id.stable);
        backend_->populateCounters(d);
        backend_->populateVolumes(d);
        auto old=healthCache_.find(d.id.stable);
        // A hotplugged replacement can reuse the same OS disk number/path.
        // Do not copy its predecessor's SMART readings or calculate a delta
        // across different devices (a large positive delta would be nonsense).
        bool replaced=false;
        if(old!=healthCache_.end()){
            const auto& p=old->second;
            replaced=(!d.serial.empty()&&!p.serial.empty()&&d.serial!=p.serial)
                   ||(d.capacityBytes!=0&&p.capacityBytes!=0&&d.capacityBytes!=p.capacityBytes)
                   ||(!d.model.empty()&&!p.model.empty()&&d.model!=p.model);
            if(replaced){previousDisk_.erase(d.id.stable);smoothedDiskWrite_.erase(d.id.stable);healthCache_.erase(old);}
        }
        const bool needHealthRefresh=refresh||replaced||old==healthCache_.end();
        old=healthCache_.find(d.id.stable);
        if(!needHealthRefresh && old!=healthCache_.end()){
            const auto& p=old->second;
            d.temperatureC=p.temperatureC;d.hostBytesWritten=p.hostBytesWritten;d.hostBytesRead=p.hostBytesRead;
            d.hostWrittenExactBytes=p.hostWrittenExactBytes;d.hostReadExactBytes=p.hostReadExactBytes;
            d.mediaErrors=p.mediaErrors;d.unsafeShutdowns=p.unsafeShutdowns;d.availableSparePercent=p.availableSparePercent;
            d.availableSpareThresholdPercent=p.availableSpareThresholdPercent;
            d.percentageUsed=p.percentageUsed;d.powerOnHours=p.powerOnHours;d.criticalWarning=p.criticalWarning;
            d.manufacturerState=p.manufacturerState;d.smartCapability=p.smartCapability;d.smartError=p.smartError;
            if(d.model.empty())d.model=p.model;
            if(d.serial.empty())d.serial=p.serial;
            if(d.firmware.empty())d.firmware=p.firmware;
        } else if(!d.physical){
            d.smartCapability={CapabilityStatus::Unsupported,"device","Virtual/mapped device has no distinct physical SMART log"};
        } else if(smartctl_.empty()){
            d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"smartctl","smartctl not installed; supported native NVMe fallback may be available"};
        } else if(!d.path.empty()){
            // Path originates only from the OS enumerator. No shell or arbitrary user arguments.
            std::string smartPath=d.path;
#ifdef _WIN32
            // smartmontools documented mapping: /dev/pdN = \.\PhysicalDriveN.
            constexpr auto prefix="PhysicalDrive";
            if(d.id.stable.rfind(prefix,0)==0)smartPath="/dev/pd"+d.id.stable.substr(std::char_traits<char>::length(prefix));
#endif
            auto r=runTool(smartctl_,{"-j","-a",smartPath},5000);
            if(r.timedOut){d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"smartctl","Timed out"};d.smartError="SMART query timed out";}
            else if(auto json=json::parse(r.output)){auto result=parseSmartctl(d,*json,s.observed);if(!result.hasUsefulData){d.smartError=result.error;}}
            else{d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"smartctl","JSON unavailable; permission or bridge limitations"};d.smartError=r.error.empty()?"Cannot read SMART JSON (access/device support)":r.error;}
            // r.exitCode is a bitmask for smartctl, NOT an unconditional failure indicator.
        } else d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"device","Missing device identifier"};
        if(needHealthRefresh && d.physical && d.smartCapability.state!=CapabilityStatus::Supported){
            // Read-only native fallback (Linux NVMe now; other OSes explicitly unavailable).
            backend_->populateNativeHealth(d);
        }
        if(needHealthRefresh){healthCache_[d.id.stable]=d;history_->appendHealth(d,s.observed);}
        if(d.diskReadBytes.value || d.diskWriteBytes.value){
            auto previous=previousDisk_.find(d.id.stable);
            if(previous!=previousDisk_.end()){
                const double elapsed=std::chrono::duration<double>(tick-previous->second.at).count();
                if(d.diskReadBytes.value){
                    if(auto readRate=counterRate(previous->second.readBytes,*d.diskReadBytes.value,elapsed))
                        d.diskReadRate={*readRate,"OS disk I/O",s.observed,"OS read bytes/s, not physical NAND activity"};
                }
                if(d.diskWriteBytes.value){
                    if(auto writeRate=counterRate(previous->second.writeBytes,*d.diskWriteBytes.value,elapsed)){
                        d.diskWriteRate={*writeRate,"OS disk I/O",s.observed,"Raw interval OS block writes, not flash/NAND wear"};
                        std::optional<double> oldSmooth;
                        if(auto it=smoothedDiskWrite_.find(d.id.stable);it!=smoothedDiskWrite_.end())oldSmooth=it->second;
                        if(auto smooth=smoothRate(oldSmooth,*writeRate)){
                            smoothedDiskWrite_[d.id.stable]=*smooth;
                            d.diskWriteRateSmoothed={*smooth,"EMA (0.35) of OS disk writes",s.observed,
                                "Display-only smoothing; alerts/history use raw observed OS rate"};
                        }
                        if(samples_%3==0)history_->append({s.observed,d.id.stable,*writeRate});
                    }else smoothedDiskWrite_.erase(d.id.stable);
                }
            }
            previousDisk_[d.id.stable]={d.diskReadBytes.value,d.diskWriteBytes.value,tick};
        }else smoothedDiskWrite_.erase(d.id.stable);
    }
    for(auto it=previousDisk_.begin();it!=previousDisk_.end();)if(!seen.contains(it->first))it=previousDisk_.erase(it);else ++it;
    for(auto it=healthCache_.begin();it!=healthCache_.end();)if(!seen.contains(it->first))it=healthCache_.erase(it);else ++it;
    for(auto it=smoothedDiskWrite_.begin();it!=smoothedDiskWrite_.end();)if(!seen.contains(it->first))it=smoothedDiskWrite_.erase(it);else ++it;
    s.processes=backend_->processes(s.unreadableProcesses);
    if(groupIoEnabled_){
        s.groupIo=backend_->groupIo();groupIoActivity_.update(s.groupIo.rows,std::chrono::steady_clock::now());
        std::sort(s.groupIo.rows.begin(),s.groupIo.rows.end(),[](const auto& a,const auto& b){return a.writeRate.value_or(-1)>b.writeRate.value_or(-1);});
    }else s.groupIo.capability={CapabilityStatus::Unsupported,"Optional service-device accounting","Disabled; enable service-device accounting to sample"};
    processActivity_.update(s.processes,tick);
    aggregateProcessTree(s.processes);
    std::sort(s.processes.begin(),s.processes.end(),[](const auto& a,const auto& b){return a.writeRate>b.writeRate || (a.writeRate==b.writeRate && a.writeBytes>b.writeBytes);});
    s.newAlerts=alerts_.evaluate(s.drives,s.observed);
    recentAlerts_.insert(recentAlerts_.end(),s.newAlerts.begin(),s.newAlerts.end());
    for(const auto& a:s.newAlerts)history_->appendAlert(a);
    if(recentAlerts_.size()>100)recentAlerts_.erase(recentAlerts_.begin(),recentAlerts_.end()-100);
    s.alerts=recentAlerts_;s.history=history_->list();
    if((++samples_)%15==0)history_->appendProcesses(s.processes,s.observed,10);
    if(samples_%20==0)history_->flush();
    return s;
}
}
