#pragma once
#include "types.hpp"
#include <algorithm>
#include <limits>
#include <map>
#include <utility>

namespace ssd {
// Keys are observed IDs, not persistent identities; TIDs may be reused.
struct TraceWriteRow {unsigned disk{},thread{};U64 bytes{},events{};};
class TraceSummary {
public:
    explicit TraceSummary(std::size_t limit=8192):limit_(limit){}
    void add(unsigned disk,unsigned thread,U64 bytes){
        if(!bytes)return;
        auto key=std::make_pair(disk,thread);
        auto it=rows_.find(key);
        if(it==rows_.end()){
            if(rows_.size()>=limit_){increment(omittedEvents_,1);increment(omittedBytes_,bytes);return;}
            it=rows_.emplace(key,TraceWriteRow{disk,thread,0,0}).first;
        }
        increment(it->second.bytes,bytes);increment(it->second.events,1);
    }
    std::vector<TraceWriteRow> rows() const{
        std::vector<TraceWriteRow> out;out.reserve(rows_.size());
        for(const auto& [_,row]:rows_)out.push_back(row);
        std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.bytes>b.bytes;});
        return out;
    }
    U64 omittedEvents() const{return omittedEvents_;}
    U64 omittedBytes() const{return omittedBytes_;}
    bool saturated() const{return saturated_;}
private:
    void increment(U64& dest,U64 value){
        if(value>std::numeric_limits<U64>::max()-dest){dest=std::numeric_limits<U64>::max();saturated_=true;}
        else dest+=value;
    }
    std::size_t limit_;
    U64 omittedEvents_{},omittedBytes_{};
    bool saturated_{false};
    std::map<std::pair<unsigned,unsigned>,TraceWriteRow> rows_;
};
}
