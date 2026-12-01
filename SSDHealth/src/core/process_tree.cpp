#include "process_tree.hpp"
#include <unordered_map>
#include <unordered_set>
#include <limits>
namespace ssd {
namespace {
U64 saturatedAdd(U64 a,U64 b){return b>std::numeric_limits<U64>::max()-a?std::numeric_limits<U64>::max():a+b;}
}
void aggregateProcessTree(std::vector<ProcessIoSnapshot>& processes){
    std::unordered_map<U64,std::size_t> index;
    for(std::size_t i=0;i<processes.size();++i){
        index[processes[i].id.pid]=i;
        processes[i].treeWriteBytes=processes[i].writeBytes;
        processes[i].treeWriteRate=processes[i].writeRate;
        processes[i].treeWriteRateAvailable=processes[i].writeRateAvailable;
        processes[i].treeProcessCount=1;
    }
    for(const auto& child:processes){
        U64 parent=child.parentPid;
        std::unordered_set<U64> seen{child.id.pid};
        while(parent>0 && seen.insert(parent).second){
            auto it=index.find(parent);if(it==index.end())break;
            auto& ancestor=processes[it->second];
            if(ancestor.id.startToken>child.id.startToken)break; // parent PID reused after child spawned
            ancestor.treeWriteBytes=saturatedAdd(ancestor.treeWriteBytes,child.writeBytes);
            ancestor.treeWriteRate+=child.writeRate;
            ancestor.treeWriteRateAvailable=ancestor.treeWriteRateAvailable&&child.writeRateAvailable;
            ++ancestor.treeProcessCount;
            parent=ancestor.parentPid;
        }
    }
}
}
