#include "nvme_log.hpp"
#include "health.hpp"
#include <array>
#include <charconv>
#include <algorithm>
#include <limits>
#include <vector>
namespace ssd {
namespace {
std::string multiplyAdd(std::string d, unsigned multiplier, unsigned add){
    unsigned carry=add;
    for(auto it=d.rbegin();it!=d.rend();++it){unsigned v=unsigned(*it-'0')*multiplier+carry;*it=char('0'+v%10);carry=v/10;}
    while(carry){d.insert(d.begin(),char('0'+carry%10));carry/=10;}
    return d;
}
std::optional<U64> parseU64(const std::string& s){
    U64 v=0;auto [p,e]=std::from_chars(s.data(),s.data()+s.size(),v);
    if(e!=std::errc{}||p!=s.data()+s.size())return {};
    return v;
}
template<class T>void assign(DriveMetric<T>& m,T value,TimePoint at,const std::string& source,std::string note={}){
    m.value=std::move(value);m.observed=at;m.source=source;m.note=std::move(note);
}
}
std::string unsigned128Decimal(const std::uint8_t* bytes){
    std::string s="0";
    for(int i=15;i>=0;--i)s=multiplyAdd(std::move(s),256,bytes[i]);
    return s;
}
std::optional<std::string> multiplyDecimal(const std::string& decimal,U64 factor){
    if(decimal.empty()||decimal.size()>64||!std::all_of(decimal.begin(),decimal.end(),[](char c){return c>='0'&&c<='9';}))return {};
    const auto f=std::to_string(factor);
    std::vector<unsigned> digits(decimal.size()+f.size(),0);
    for(int i=int(decimal.size())-1;i>=0;--i){
        for(int j=int(f.size())-1;j>=0;--j){
            auto sum=unsigned(decimal[i]-'0')*unsigned(f[j]-'0')+digits[i+j+1];
            digits[i+j+1]=sum%10;
            digits[i+j]+=sum/10;
        }
    }
    std::string result;bool leading=true;
    for(auto n:digits){if(n||!leading){result+=char('0'+n);leading=false;}}
    return result.empty()?std::string("0"):result;
}
bool parseNvmeSmartLog(PhysicalDrive& d,const std::uint8_t* b,std::size_t len,TimePoint at,const std::string& src){
    if(!b||len<192)return false;
    assign(d.criticalWarning,U64(b[0]),at,src,"NVMe critical warning bitmask");
    const unsigned kelvin=unsigned(b[1])|(unsigned(b[2])<<8);
    if(kelvin>=200&&kelvin<450)assign(d.temperatureC,double(int(kelvin)-273),at,src,"NVMe composite temperature, Kelvin converted to Celsius");
    assign(d.availableSparePercent,U64(b[3]),at,src,"NVMe device-reported available spare");
    assign(d.availableSpareThresholdPercent,U64(b[4]),at,src,"NVMe firmware-reported spare threshold");
    assign(d.percentageUsed,U64(b[5]),at,src,"NVMe device-reported percentage used; can exceed 100%");
    auto assignCounter=[&](std::size_t offset,DriveMetric<U64>& metric,DriveMetric<std::string>* exact,bool dataUnits,std::string description){
        const std::string decimal=unsigned128Decimal(b+offset);
        auto bytes=dataUnits?multiplyDecimal(decimal,512000):std::optional<std::string>(decimal);
        if(!bytes)return;
        if(auto small=parseU64(*bytes))assign(metric,*small,at,src,description);
        else if(exact)assign(*exact,*bytes,at,src,description+" (exact >64-bit counter)");
    };
    assignCounter(32,d.hostBytesRead,&d.hostReadExactBytes,true,"NVMe host read bytes, 512,000 bytes/data unit; not NAND wear");
    assignCounter(48,d.hostBytesWritten,&d.hostWrittenExactBytes,true,"NVMe host written bytes, 512,000 bytes/data unit; not NAND wear");
    assignCounter(128,d.powerOnHours,nullptr,false,"Device-reported hours");
    assignCounter(144,d.unsafeShutdowns,nullptr,false,"Device-reported unsafe shutdowns");
    assignCounter(160,d.mediaErrors,nullptr,false,"Device-reported media errors");
    d.smartCapability={CapabilityStatus::Supported,src,"NVMe SMART/Health log"};
    return true;
}
}
