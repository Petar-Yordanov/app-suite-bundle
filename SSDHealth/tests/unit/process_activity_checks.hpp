#pragma once
#include "process_activity.hpp"
inline void checkProcessActivity(){
    using namespace ssd;
    CHECK(systemdService("0::/system.slice/sshd.service\n")=="sshd.service");
    CHECK(systemdService("9:cpu,cpuacct:/whatever.service\n1:name=systemd:/system.slice/docker.service\n")=="docker.service");
    CHECK(systemdService("0::/user.slice/user-1000.slice/user@1000.service/app.slice/example.service\n")=="example.service");
    CHECK(systemdService("0::/user.slice/user@1000.service/app.scope\n").empty());
    CHECK(systemdService("0::/user.slice/user@1000.service\n").empty());
    CHECK(systemdService("0::/system.slice/docker-abc.scope\n").empty());
    CHECK(systemdService("7:cpu:/foo.service\n").empty());
    CHECK(systemdService("invalid\n0::no-leading-slash.service\n").empty());
    CHECK(systemdService(std::string(65537,'a')).empty());
    CHECK(systemdService("0::/system.slice/foo.service/child\n")=="foo.service");
    ProcessActivity tracker;auto t=std::chrono::steady_clock::now();
    ProcessIoSnapshot p;p.id={99,1};p.writeBytes=100;
    std::vector<ProcessIoSnapshot> processes{p};tracker.update(processes,t);
    CHECK(!processes[0].writeRateAvailable&&processes[0].observedWriteBytes==0);
    processes[0].writeBytes=200;tracker.update(processes,t+std::chrono::seconds(2));
    CHECK(processes[0].writeRateAvailable&&processes[0].writeRate==50);
    CHECK(processes[0].observedWriteBytes==100);
    processes[0].writeBytes=220;tracker.update(processes,t+std::chrono::seconds(3));
    CHECK(processes[0].observedWriteBytes==120);
    tracker.resetBaselines();processes[0].writeBytes=1000;tracker.update(processes,t+std::chrono::seconds(5));
    CHECK(!processes[0].writeRateAvailable&&processes[0].observedWriteBytes==120);
    processes[0].writeBytes=1050;tracker.update(processes,t+std::chrono::seconds(6));
    CHECK(processes[0].observedWriteBytes==170);
    processes[0].writeBytes=20;tracker.update(processes,t+std::chrono::seconds(7));
    CHECK(!processes[0].writeRateAvailable&&processes[0].observedWriteBytes==170);
    processes[0].writeBytes=500;tracker.update(processes,t+std::chrono::minutes(10));
    CHECK(!processes[0].writeRateAvailable&&processes[0].observedWriteBytes==170);
    processes[0].id.startToken=2;tracker.update(processes,t+std::chrono::minutes(11));
    CHECK(!processes[0].writeRateAvailable&&processes[0].observedWriteBytes==0);
    processes.clear();tracker.update(processes,t+std::chrono::minutes(12));
    processes.push_back(p);tracker.update(processes,t+std::chrono::minutes(13));
    CHECK(!processes[0].writeRateAvailable&&processes[0].observedWriteBytes==0);
}

