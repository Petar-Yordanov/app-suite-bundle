#pragma once
#include "types.hpp"
#include <algorithm>
#include <limits>
#include <map>
#include <tuple>

namespace ssd {
// ETW timestamps are converted by ProcessTrace to 100 ns units. Tokens are
// capture-local observations, not machine-wide process identities.
struct CorrelatedWrite {unsigned disk{},pid{};U64 lifetime{},bytes{},events{};};
class TraceCorrelation {
public:
    explicit TraceCorrelation(std::size_t limit=65536,std::size_t rowLimit=8192)
        :limit_(limit),rowLimit_(rowLimit){}
    void invalidate(){reliable_=false;}
    bool reliable() const{return reliable_;}
    U64 omittedBytes() const{return omittedBytes_;}
    U64 omittedEvents() const{return omittedEvents_;}
    bool saturated() const{return saturated_;}
    std::size_t pending() const{return pending_.size();}
    void processStart(U64 time,unsigned pid){
        observe(time);if(!reliable_||!pid)return;
        if(!processes_.contains(pid)&&processes_.size()>=limit_){invalidate();return;}
        if(sequence_==std::numeric_limits<U64>::max()){invalidate();return;}
        processes_[pid]={++sequence_,time};
    }
    void processEnd(U64 time,unsigned pid){observe(time);processes_.erase(pid);}
    void threadStart(U64 time,unsigned tid,unsigned pid){
        observe(time);if(!reliable_||!tid)return;
        threads_.erase(tid);
        auto process=processes_.find(pid);
        if(process==processes_.end())return;
        if(threads_.size()>=limit_){invalidate();return;}
        threads_[tid]={pid,process->second.token,time};
    }
    void threadEnd(U64 time,unsigned tid,unsigned pid){
        observe(time);auto it=threads_.find(tid);
        if(it!=threads_.end()){
            if(it->second.pid!=pid){invalidate();return;}
            threads_.erase(it);
        }
    }
    // All operation-init types invalidate reused IRP addresses. Only a
    // write-init can establish write attribution.
    void begin(U64 time,U64 irp,unsigned tid,bool write){
        observe(time);if(!reliable_||!irp)return;
        if(auto previous=pending_.find(irp);previous!=pending_.end()){
            previous->second={time,tid,0,0};return;
        }
        if(!write)return;
        if(pending_.size()>=limit_){invalidate();return;}
        Pending p{time,tid,0,0};
        if(auto t=threads_.find(tid);t!=threads_.end()&&t->second.time<time){
            auto process=processes_.find(t->second.pid);
            if(process!=processes_.end()&&process->second.token==t->second.token&&process->second.time<time){
                p.pid=t->second.pid;p.token=t->second.token;
            }
        }
        pending_.emplace(irp,p);
    }
    // Read/flush completion also retires pending IRPs; never counts bytes.
    void retire(U64 time,U64 irp){observe(time);pending_.erase(irp);}
    void complete(U64 time,U64 irp,unsigned tid,unsigned disk,U64 bytes){
        observe(time);unsigned pid=0;U64 token=0;
        if(auto p=pending_.find(irp);p!=pending_.end()){
            const auto v=p->second;pending_.erase(p);
            if(reliable_&&tid&&tid==v.tid&&time>v.time&&time-v.time<=300000000ULL){
                pid=v.pid;token=v.token;
            }
        }
        if(!bytes)return;
        auto key=std::make_tuple(disk,pid,token);auto it=rows_.find(key);
        if(it==rows_.end()){
            if(rows_.size()>=rowLimit_){add(omittedBytes_,bytes);add(omittedEvents_,1);return;}
            it=rows_.emplace(key,CorrelatedWrite{disk,pid,token,0,0}).first;
        }
        add(it->second.bytes,bytes);add(it->second.events,1);
    }
    // Never present earlier attribution if the event stream was unreliable.
    std::vector<CorrelatedWrite> rows() const{
        if(!reliable_)return {};
        std::vector<CorrelatedWrite> out;out.reserve(rows_.size());
        for(const auto& [_,row]:rows_)out.push_back(row);
        std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.bytes>b.bytes;});
        return out;
    }
private:
    void observe(U64 time){if(!time||time<lastTime_)invalidate();lastTime_=time;}
    void add(U64& dest,U64 value){
        if(value>std::numeric_limits<U64>::max()-dest){dest=std::numeric_limits<U64>::max();saturated_=true;}
        else dest+=value;
    }
    struct Process {U64 token{},time{};};
    struct Thread {unsigned pid{};U64 token{},time{};};
    struct Pending {U64 time{};unsigned tid{},pid{};U64 token{};};
    std::size_t limit_,rowLimit_;
    U64 sequence_{},lastTime_{},omittedBytes_{},omittedEvents_{};
    bool reliable_{true},saturated_{false};
    std::map<unsigned,Process> processes_;
    std::map<unsigned,Thread> threads_;
    std::map<U64,Pending> pending_;
    std::map<std::tuple<unsigned,unsigned,U64>,CorrelatedWrite> rows_;
};
}
