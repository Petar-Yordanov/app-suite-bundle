#pragma once
#include "trace_correlation.hpp"
#include "linux_trace_report.hpp"
#include <sstream>
inline void checkTracing(){
    using namespace ssd;
    TraceCorrelation trace;
    trace.processStart(1,100);trace.threadStart(2,42,100);
    trace.begin(3,10,42,true);trace.complete(4,10,42,0,1000);
    auto rows=trace.rows();CHECK(rows.size()==1&&rows[0].pid==100&&rows[0].bytes==1000);
    auto first=rows[0].lifetime;CHECK(first!=0);
    trace.begin(5,11,42,true);
    trace.threadEnd(6,42,100);trace.processEnd(7,100);
    trace.processStart(8,100);trace.threadStart(9,42,100);
    trace.complete(10,11,42,0,2000); // pending request belonged to old process
    trace.begin(11,12,42,true);trace.complete(12,12,42,0,4000);
    rows=trace.rows();
    CHECK(rows.size()==2&&rows[0].bytes==4000&&rows[0].lifetime!=first);
    CHECK(rows[1].bytes==3000&&rows[1].lifetime==first&&rows[1].events==2);
    trace.complete(13,13,42,0,500); // missing init cannot infer current PID
    trace.begin(14,14,42,true);trace.begin(15,14,42,true);trace.complete(16,14,42,0,700);
    trace.begin(17,15,42,true);trace.complete(18,15,99,0,200);
    trace.begin(19,16,42,true);trace.retire(20,16);trace.complete(21,16,42,0,100);
    trace.begin(22,17,42,true);trace.begin(23,17,42,false);trace.complete(24,17,42,0,100);
    trace.begin(25,18,42,true);trace.complete(300000026,18,42,0,100);
    rows=trace.rows();
    auto unknown=std::find_if(rows.begin(),rows.end(),[](const auto& r){return r.pid==0;});
    CHECK(unknown!=rows.end()&&unknown->bytes==1700&&unknown->events==6);
    CHECK(trace.pending()==0);
    trace.invalidate();CHECK(!trace.reliable()&&trace.rows().empty());
    TraceCorrelation unordered;unordered.processStart(3,1);unordered.threadStart(2,1,1);
    CHECK(!unordered.reliable());
    TraceCorrelation sameTime;sameTime.processStart(1,1);sameTime.threadStart(2,1,1);
    sameTime.begin(2,1,1,true);sameTime.complete(3,1,1,0,12);
    CHECK(sameTime.rows()[0].pid==0);
    TraceCorrelation stale;stale.processStart(1,1);stale.threadStart(2,1,1);
    stale.processEnd(3,1);stale.processStart(4,1);
    stale.begin(5,1,1,true);stale.complete(6,1,1,0,22);
    CHECK(stale.rows()[0].pid==0);
    TraceCorrelation mismatched;mismatched.processStart(1,1);mismatched.threadStart(2,1,1);mismatched.threadEnd(3,1,2);
    CHECK(!mismatched.reliable());
    TraceCorrelation capped(1,1);capped.processStart(1,1);capped.processStart(2,2);
    CHECK(!capped.reliable());
    TraceCorrelation pendingCap(1,1);pendingCap.begin(1,1,0,true);pendingCap.begin(2,2,0,true);
    CHECK(!pendingCap.reliable());
    TraceCorrelation rowCap(100,1);rowCap.complete(1,1,0,0,20);rowCap.complete(2,2,0,1,30);
    CHECK(rowCap.omittedEvents()==1&&rowCap.omittedBytes()==30);
    rowCap.complete(3,3,0,0,std::numeric_limits<U64>::max());CHECK(rowCap.saturated());
    CHECK(rowCap.rows()[0].bytes==std::numeric_limits<U64>::max());
    const std::string prefix="SSDHEALTH_BLOCK_V1\nSSDHEALTH_BLOCK_END\n";
    std::string error;
    auto parse=[&](const std::string& str){std::istringstream input(str);return parseLinuxTrace(input,error);};
    auto report=parse(prefix+"@total_bytes: 800\n@write_bytes[8, 0, 1, 2]: 100\n@write_bytes[259, 1, 0, 0]: 500\n");
    CHECK(report&&report->total==800&&report->omitted==200&&report->rows.size()==2);
    CHECK(report&&report->rows[0].major==259&&report->rows[0].pid==0);
    report=parse(prefix+"@total_bytes: 0");CHECK(report&&report->rows.empty()&&report->omitted==0);
    CHECK(!parse("SSDHEALTH_BLOCK_V1\n@total_bytes: 0\n"));
    CHECK(!parse(prefix+"@total_bytes: 1\n@total_bytes: 2\n"));
    CHECK(!parse(prefix+"@total_bytes: 0\n@write_bytes[8, 0, 1, 2]: 1\n"));
    CHECK(!parse(prefix+"@total_bytes: 1\n@write_bytes[8, 0, 1, 2]: 1\n@write_bytes[8, 0, 1, 2]: 1\n"));
    CHECK(!parse(prefix+"@total_bytes: 1\n@write_bytes[8, 0, 1]: 1\n"));
    CHECK(!parse(prefix+"@total_bytes: 1\n@write_bytes[8, 0, -1, 0]: 1\n"));
    CHECK(!parse(prefix+"@total_bytes: 1\n@write_bytes[4096, 0, 1, 2]: 1\n"));
    CHECK(!parse(prefix+"@total_bytes: 18446744073709551616\n"));
    CHECK(!parse(prefix+"@total_bytes: 18446744073709551615\n@write_bytes[8, 0, 1, 2]: 18446744073709551615\n@write_bytes[8, 1, 1, 2]: 1\n"));
    CHECK(!parse(prefix+std::string(512,'x')));
    CHECK(!parse(prefix+"@total_bytes: 0\nunknown output\n"));
    CHECK(!parse(prefix+"SSDHEALTH_BLOCK_END\n@total_bytes: 0\n"));
}
