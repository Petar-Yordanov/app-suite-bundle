#include "health.hpp"
#include "nvme_log.hpp"
#include <limits>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <charconv>
namespace ssd {
std::string maskSerial(const std::string& s) { if(s.empty())return "Unavailable";return s.size()<=4?"••••":"••••"+s.substr(s.size()-4); }
std::optional<U64> safeMultiply(U64 a,U64 b){if(b && a>std::numeric_limits<U64>::max()/b)return std::nullopt;return a*b;}
std::optional<double> smoothRate(std::optional<double> previous,double current,double alpha){
    if(!std::isfinite(current)||current<0||!std::isfinite(alpha)||alpha<=0||alpha>1)return std::nullopt;
    if(!previous||!std::isfinite(*previous)||*previous<0)return current;
    return alpha*current+(1-alpha)*(*previous);
}
std::optional<double> counterRate(std::optional<U64> p,U64 c,double sec){if(!p||sec<=0||sec>300||!std::isfinite(sec)||c<*p)return std::nullopt;return double(c-*p)/sec;}
namespace {
template<typename T> void assign(DriveMetric<T>& metric,std::optional<T> v,TimePoint time,std::string source,std::string note={}){
    if(!v)return;
    metric.value=*v;metric.observed=time;metric.source=std::move(source);metric.note=std::move(note);
}
std::optional<U64> raw(const json::Value& v){
    if(auto n=v.u64())return n;
    if(auto n=v.at("value").u64())return n;
    if(auto n=v.at("string").u64())return n;
    return std::nullopt;
}
std::optional<std::string> bigCounter(const json::Value& v){
    auto decode=[](std::optional<std::string> s)->std::optional<std::string>{
        if(!s||s->size()>90||s->empty())return {};
        std::string digits;
        for(char c:*s){
            if(c>='0'&&c<='9')digits+=c;
            else if(c!=','&&c!=' ')return {};
        }
        if(digits.empty())return {};
        auto first=digits.find_first_not_of('0');
        return first==std::string::npos?std::string("0"):digits.substr(first);
    };
    // Use raw value first; use smartctl's exact string sibling when the raw
    // JSON numeric value is too large for its representation.
    if(auto n=decode(v.str()))return n;
    if(auto n=decode(v.at("value").str()))return n;
    return decode(v.at("string").str());
}
void nvmeUnits(DriveMetric<U64>& normal,DriveMetric<std::string>& exact,
               const json::Value& v,TimePoint at,const std::string& name){
    auto decimal=bigCounter(v);if(!decimal)return;
    auto bytes=multiplyDecimal(*decimal,512000);if(!bytes)return;
    U64 small=0;auto [end,err]=std::from_chars(bytes->data(),bytes->data()+bytes->size(),small);
    if(err==std::errc{}&&end==bytes->data()+bytes->size())
        assign(normal,std::optional<U64>(small),at,"NVMe SMART",name+"; 512,000 bytes per data unit, not NAND writes");
    else assign(exact,std::optional<std::string>(*bytes),at,"NVMe SMART",name+"; exact 128-bit counter, not NAND writes");
}
}
HealthParseResult parseSmartctl(PhysicalDrive& d,const json::Value& root,TimePoint at){
    if(root.kind!=json::Value::Object)return {false,"smartctl output is not an object"};
    auto model=root.at("model_name").str();if(model && !model->empty())d.model=*model;
    auto serial=root.at("serial_number").str();if(serial)d.serial=*serial;
    auto firmware=root.at("firmware_version").str();if(firmware)d.firmware=*firmware;
    auto passing=root.at("smart_status").at("passed");
    if(passing.kind==json::Value::Bool)d.manufacturerState=passing.scalar=="true"?"PASSED":"FAILED";
    auto nvme=root.at("nvme_smart_health_information_log");
    bool useful=false;
    if(nvme.kind==json::Value::Object){
        assign(d.percentageUsed,raw(nvme.at("percentage_used")),at,"NVMe SMART","Device-reported used percentage; may exceed 100%");
        assign(d.availableSparePercent,raw(nvme.at("available_spare")),at,"NVMe SMART");
        assign(d.availableSpareThresholdPercent,raw(nvme.at("available_spare_threshold")),at,"NVMe SMART");
        assign(d.mediaErrors,raw(nvme.at("media_errors")),at,"NVMe SMART");
        assign(d.unsafeShutdowns,raw(nvme.at("unsafe_shutdowns")),at,"NVMe SMART");
        assign(d.powerOnHours,raw(nvme.at("power_on_hours")),at,"NVMe SMART");
        assign(d.criticalWarning,raw(nvme.at("critical_warning")),at,"NVMe SMART");
        nvmeUnits(d.hostBytesWritten,d.hostWrittenExactBytes,nvme.at("data_units_written"),at,"Host bytes written");
        nvmeUnits(d.hostBytesRead,d.hostReadExactBytes,nvme.at("data_units_read"),at,"Host bytes read");
        if(auto n=raw(nvme.at("temperature"))) {
            // smartctl NVMe JSON temperature in Celsius; 0/implausible means unknown
            if(*n>0&&*n<180)assign(d.temperatureC,std::optional<double>(double(*n)),at,"NVMe SMART");
        }
        useful=d.percentageUsed.available()||d.availableSparePercent.available()||
            d.mediaErrors.available()||d.unsafeShutdowns.available()||
            d.powerOnHours.available()||d.criticalWarning.available()||
            d.temperatureC.available()||d.hostBytesWritten.available()||
            d.hostWrittenExactBytes.available()||d.hostBytesRead.available()||
            d.hostReadExactBytes.available();
    }
    auto temp=root.at("temperature").at("current");
    if(auto v=raw(temp);v&&*v>0&&*v<180)assign(d.temperatureC,std::optional<double>(double(*v)),at,"SMART temperature");
    auto hours=root.at("power_on_time").at("hours");if(auto v=raw(hours))assign(d.powerOnHours,v,at,"SMART");
    // SATA attributes have vendor-specific raw interpretation: display only explicitly normalized fields.
    if(root.at("ata_smart_attributes").kind==json::Value::Object)useful=true;
    if(passing.kind==json::Value::Bool)useful=true;
    if(d.temperatureC.available()||d.hostBytesWritten.available()||d.powerOnHours.available())useful=true;
    if(useful)d.smartCapability={CapabilityStatus::Supported,"smartctl JSON","Available fields vary by device"};
    else {
        auto available=root.at("smart_support").at("available");
        auto enabled=root.at("smart_support").at("enabled");
        if(available.kind==json::Value::Bool&&available.scalar=="false")
            d.smartCapability={CapabilityStatus::Unsupported,"smartctl JSON","Device reports no SMART support"};
        else if(enabled.kind==json::Value::Bool&&enabled.scalar=="false")
            d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"smartctl JSON","SMART is disabled on the device"};
        else d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"smartctl JSON","No supported health metrics returned"};
    }
    if(auto err=root.at("smartctl").at("messages").at(0).at("string").str()){
        d.smartError=*err;
        auto lower=*err;std::transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
        if(!useful && (lower.find("permission")!=std::string::npos || lower.find("access denied")!=std::string::npos))
            d.smartCapability={CapabilityStatus::PermissionDenied,"smartctl JSON",*err};
    }
    return {useful,useful?"":"No normalized health metrics present"};
}
}
