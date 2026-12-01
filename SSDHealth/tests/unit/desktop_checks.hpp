#pragma once
#include "desktop_policy.hpp"
#include "collector_lock.hpp"
#include "probe_options.hpp"
#include <fstream>

inline void checkDesktopPolicies(){
    using namespace ssd;
    CHECK(!mayHideWindow({false,false},{true,true}));
    CHECK(!mayHideWindow({true,false},{true,true}));
    CHECK(!mayHideWindow({false,true},{false,true}));
    CHECK(mayHideWindow({false,true},{true,false}));
    CHECK(!wantsTray({false,false},{true,true}));
    CHECK(wantsTray({true,false},{true,true}));
    CHECK(wantsTray({false,true},{true,false}));
    CHECK(!wantsTray({true,false},{true,false}));
    CHECK(!mayNotify({true,true},{false,true}));
    CHECK(!mayNotify({true,true},{true,false}));
    CHECK(!mayNotify({false,true},{true,true}));
    CHECK(mayNotify({true,false},{true,true}));
    const auto now=Clock::now();
    std::vector<Alert> events{{"a","drive A","Hot","Temperature high","warning",now},
                              {"b","drive B","SMART failed","Health error","critical",now},
                              {"c","drive C","Write rate","Busy","warning",now}};
    CHECK(!presentAlerts({}, {},720));
    CHECK(!presentAlerts(events,{true,22*60,8*60},60));
    auto notice=presentAlerts(events,{true,22*60,8*60},720);
    CHECK(notice&&notice->critical&&notice->title=="SMART failed");
    CHECK(notice&&notice->message.find("2 more in Alerts")!=std::string::npos);
    auto warning=presentAlerts({events.front()},{},720);
    CHECK(warning&&!warning->critical&&warning->title=="Hot");
    CHECK(events.size()==3); // presentation never consumes underlying records
    NotificationThrottle throttle;auto tick=std::chrono::steady_clock::now();
    CHECK(throttle.allow(tick));CHECK(!throttle.allow(tick));
    CHECK(!throttle.allow(tick+std::chrono::seconds(59)));CHECK(throttle.allow(tick+std::chrono::seconds(60)));
    CHECK(!throttle.allow(tick+std::chrono::seconds(61)));CHECK(throttle.allow(tick+std::chrono::seconds(120)));
    std::string error;
    auto diagnosis=parseProbeOptions({"--diagnose","--json"},error);CHECK(diagnosis&&diagnosis->diagnose&&diagnosis->json);
    CHECK(!parseProbeOptions({"--diagnose","--watch"},error));
    CHECK(!parseProbeOptions({"--diagnose","--process-limit","1"},error));
    auto unlimited=parseProbeOptions({"--json","--process-limit","0"},error);CHECK(unlimited&&unlimited->processLimit==0);
    CHECK(!parseProbeOptions({"--process-limit","100001"},error));
    CHECK(!parseProbeOptions({"--watch","--process-limit","5"},error));
    auto normal=parseProbeOptions({},error);CHECK(normal&&!normal->watch&&!normal->once);
    auto watch=parseProbeOptions({"--watch","--interval","12","--samples","3"},error);
    CHECK(watch&&watch->watch&&watch->intervalSeconds==12&&watch->sampleLimit==3);
    CHECK(!parseProbeOptions({"--watch","--once"},error));
    CHECK(!parseProbeOptions({"--watch","--json"},error));
    CHECK(!parseProbeOptions({"--interval","4"},error));
    CHECK(!parseProbeOptions({"--watch","--interval","0"},error));
    CHECK(!parseProbeOptions({"--watch","--interval","61"},error));
    CHECK(!parseProbeOptions({"--watch","--interval","4foo"},error));
    CHECK(!parseProbeOptions({"--watch","--samples"},error));
    CHECK(!parseProbeOptions({"--watch","--samples","99999999999999"},error));
    CHECK(!parseProbeOptions({"--watch","--samples","1","--samples","2"},error));
    CHECK(parseProbeOptions({"--once","--json"},error).has_value());
    const auto dir=std::filesystem::temp_directory_path()/("ssdhealth-lock-test-"+std::to_string(tick.time_since_epoch().count()));
    const bool created=std::filesystem::create_directory(dir);CHECK(created);if(!created)return;
    {
        CollectorLock a(dir);bool rejected=false;
        try{CollectorLock b(dir);}catch(const std::exception&){rejected=true;}
        CHECK(rejected);CHECK(std::filesystem::exists(dir/"collector.lock"));
        CollectorLock separate(dir/"separate");CHECK(std::filesystem::exists(dir/"separate"/"collector.lock"));
    }
    {CollectorLock next(dir);CHECK(std::filesystem::exists(dir/"collector.lock"));}
    std::filesystem::remove_all(dir);
}
