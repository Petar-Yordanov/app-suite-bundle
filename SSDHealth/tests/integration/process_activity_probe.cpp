#include "process_activity.hpp"
#include <iostream>
#include <algorithm>
#include <thread>
int passed=0,failed=0;
#define CHECK(test) do { if(!(test)){std::cerr<<"FAIL "<<__LINE__<<" "<<#test<<'\n';++failed;}else ++passed; }while(false)
#include "../unit/process_activity_checks.hpp"
int main(){
    checkProcessActivity();
    auto backend=ssd::makePlatformBackend();
    unsigned denied=0;
    auto rows=backend->processes(denied);
    ssd::ProcessActivity tracker;
    tracker.update(rows,std::chrono::steady_clock::now());
    CHECK(std::none_of(rows.begin(),rows.end(),[](const auto& p){return p.writeRateAvailable;}));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    rows=backend->processes(denied);
    tracker.update(rows,std::chrono::steady_clock::now());
    auto rated=std::count_if(rows.begin(),rows.end(),[](const auto& p){return p.writeRateAvailable;});
    auto labelled=std::count_if(rows.begin(),rows.end(),[](const auto& p){return !p.serviceNames.empty();});
    CHECK(!backend->platformDiagnostics().empty());
    std::cout<<"Live readable="<<rows.size()<<", rated="<<rated<<", service-labelled="<<labelled<<", denied="<<denied<<'\n';
    std::cout<<"Process activity checks: "<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
