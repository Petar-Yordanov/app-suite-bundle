#pragma once
#include "group_io.hpp"
#include "trace_summary.hpp"
inline void checkGroupIo(){
    using namespace ssd;
    auto counters=parseGroupIoStat("8:0 rbytes=18446744073709551615 wbytes=200 rios=2\n259:1 wbytes=0 rbytes=12\n");
    CHECK(counters&&counters->size()==2);
    CHECK(counters&&(*counters)[0].readBytes==18446744073709551615ULL);
    CHECK(counters&&(*counters)[1].device=="259:1"&&(*counters)[1].writeBytes==0);
    CHECK(parseGroupIoStat("")->empty());
    CHECK(!parseGroupIoStat("8:0 rbytes=1 wbytes=18446744073709551616"));
    CHECK(!parseGroupIoStat("8:0 rbytes=1 wbytes=-3"));
    CHECK(!parseGroupIoStat("8:0 rbytes=1"));
    CHECK(!parseGroupIoStat("8:0 rbytes=1 wbytes=2 wbytes=3"));
    CHECK(!parseGroupIoStat("8:0 rbytes=1 wbytes=2\n08:00 rbytes=5 wbytes=3"));
    CHECK(!parseGroupIoStat("oops rbytes=0 wbytes=0"));
    CHECK(!parseGroupIoStat(std::string(4097,'x')));
    CHECK(isServiceGroup("sshd.service")&&!isServiceGroup("user@1000.service")&&!isServiceGroup("app.scope"));
    GroupIoActivity activity;auto t=std::chrono::steady_clock::now();
    std::vector<GroupIoSample> rows{{"/a.service","group1","8:0","device1","sda",200,400,{},{}}};
    activity.update(rows,t);CHECK(!rows[0].writeRate);
    rows[0].writeBytes=600;rows[0].readBytes=300;activity.update(rows,t+std::chrono::seconds(2));
    CHECK(rows[0].writeRate==100&&rows[0].readRate==50);
    rows[0].writeBytes=1;activity.update(rows,t+std::chrono::seconds(3));
    CHECK(!rows[0].writeRate&&rows[0].readRate==0);
    rows[0].groupIdentity="replacement";activity.update(rows,t+std::chrono::seconds(4));CHECK(!rows[0].writeRate);
    rows[0].deviceIdentity="new-device";activity.update(rows,t+std::chrono::seconds(5));CHECK(!rows[0].writeRate);
    rows[0].writeBytes=100;activity.update(rows,t+std::chrono::minutes(10));CHECK(!rows[0].writeRate);
    auto saved=rows[0];rows.clear();activity.update(rows,t+std::chrono::minutes(11));
    rows.push_back(saved);activity.update(rows,t+std::chrono::minutes(12));CHECK(!rows[0].writeRate);
    rows[0].deviceIdentity.clear();activity.update(rows,t+std::chrono::minutes(12)+std::chrono::seconds(1));
    activity.update(rows,t+std::chrono::minutes(12)+std::chrono::seconds(2));CHECK(!rows[0].writeRate);
    rows[0].deviceIdentity="device2";activity.update(rows,t+std::chrono::minutes(13));
    activity.reset();activity.update(rows,t+std::chrono::minutes(13)+std::chrono::seconds(1));CHECK(!rows[0].writeRate);
    TraceSummary trace(2);
    trace.add(0,42,100);trace.add(0,42,200);trace.add(1,0,500);trace.add(1,43,30);
    auto traced=trace.rows();
    CHECK(traced.size()==2&&traced[0].disk==1&&traced[0].thread==0&&traced[0].bytes==500);
    CHECK(traced[1].bytes==300&&traced[1].events==2);
    CHECK(trace.omittedEvents()==1&&trace.omittedBytes()==30);
    trace.add(0,42,std::numeric_limits<U64>::max());CHECK(trace.saturated());
    CHECK(trace.rows()[0].bytes==std::numeric_limits<U64>::max());
}
