#include "probe_options.hpp"
#include <charconv>

namespace ssd {
std::optional<ProbeOptions> parseProbeOptions(const std::vector<std::string>& args,std::string& error){
    error.clear();ProbeOptions out;bool interval=false,limit=false,processLimit=false;
    auto invalid=[&](std::string message)->std::optional<ProbeOptions>{error=std::move(message);return {};};
    for(std::size_t i=0;i<args.size();++i){
        const auto& arg=args[i];
        if(arg=="--json")out.json=true;
        else if(arg=="--once")out.once=true;
        else if(arg=="--watch")out.watch=true;
        else if(arg=="--groups")out.groups=true;
        else if(arg=="--diagnose")out.diagnose=true;
        else if(arg=="--help")out.help=true;
        else if(arg=="--interval"||arg=="--samples"||arg=="--process-limit"){
            if(i+1==args.size())return invalid("Missing value for "+arg);
            const auto& value=args[++i];unsigned n=0;const auto [end,ec]=std::from_chars(value.data(),value.data()+value.size(),n);
            if(ec!=std::errc{}||end!=value.data()+value.size()||(n==0&&arg!="--process-limit"))return invalid("Invalid positive integer for "+arg);
            if(arg=="--process-limit"){
                if(processLimit||n>100000)return invalid("--process-limit must be specified once, from 0 to 100000");
                out.processLimit=n;processLimit=true;
            }else if(arg=="--interval"){
                if(interval||n>60)return invalid("--interval must be specified once, in seconds from 1 to 60");
                out.intervalSeconds=n;interval=true;
            }else{
                if(limit||n>1000000)return invalid("--samples must be specified once, from 1 to 1000000");
                out.sampleLimit=n;limit=true;
            }
        }else return invalid("Unknown argument: "+arg);
    }
    if(out.diagnose&&(out.watch||out.once||out.groups||interval||limit||processLimit))return invalid("--diagnose cannot be combined with sampling or process options");
    if(out.watch&&processLimit)return invalid("--process-limit is for snapshot mode only");
    if(out.watch&&(out.once||out.json))return invalid("--watch cannot be combined with --once or --json");
    if(out.watch&&out.groups)return invalid("--groups requires snapshot mode; group history is not persisted");
    if(!out.watch&&(interval||limit))return invalid("--interval and --samples require --watch");
    return out;
}
}
