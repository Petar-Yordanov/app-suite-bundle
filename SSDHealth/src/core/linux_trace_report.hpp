#pragma once
#include "types.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <istream>
#include <limits>
#include <set>
#include <string_view>

namespace ssd {
struct LinuxTraceRow {unsigned major{},minor{},pid{},tid{};U64 bytes{};};
struct LinuxTraceReport {
    std::vector<LinuxTraceRow> rows;
    U64 total{},omitted{};
};
inline std::optional<LinuxTraceReport> parseLinuxTrace(std::istream& in,std::string& error){
    LinuxTraceReport report;error.clear();
    bool start=false,end=false,total=false;U64 sum=0;
    std::set<std::array<unsigned,4>> keys;
    auto fail=[&](std::string message)->std::optional<LinuxTraceReport>{error=std::move(message);return {};};
    auto trim=[](std::string_view s){
        while(!s.empty()&&(s.front()==' '||s.front()=='\t'||s.front()=='\r'))s.remove_prefix(1);
        while(!s.empty()&&(s.back()==' '||s.back()=='\t'||s.back()=='\r'))s.remove_suffix(1);
        return s;
    };
    auto number=[&](std::string_view token)->std::optional<U64>{
        token=trim(token);if(token.empty())return {};
        U64 value=0;const auto [p,ec]=std::from_chars(token.data(),token.data()+token.size(),value);
        if(ec!=std::errc{}||p!=token.data()+token.size())return {};
        return value;
    };
    char line[512];std::size_t lines=0;
    while(in.getline(line,sizeof(line))){
        if(++lines>4200)return fail("Too many input lines");
        // gcount includes the consumed delimiter, but not when EOF terminates a line.
        const auto count=static_cast<std::size_t>(in.gcount())-(in.eof()?0:1);
        auto s=trim(std::string_view(line,count));
        if(s.empty())continue;
        if(s=="SSDHEALTH_BLOCK_V1"){if(start||end)return fail("Duplicate/misordered start");start=true;continue;}
        if(s=="SSDHEALTH_BLOCK_END"){if(!start||end)return fail("Duplicate/misordered end");end=true;continue;}
        if(!start||!end)return fail("Output outside completed capture");
        constexpr std::string_view totalPrefix="@total_bytes:";
        constexpr std::string_view rowPrefix="@write_bytes[";
        if(s.starts_with(totalPrefix)){
            auto n=number(s.substr(totalPrefix.size()));if(total||!n)return fail("Invalid/duplicate total");
            report.total=*n;total=true;continue;
        }
        if(!s.starts_with(rowPrefix))return fail("Unexpected capture output");
        auto close=s.find("]:",rowPrefix.size());if(close==std::string_view::npos)return fail("Malformed map row");
        auto fields=s.substr(rowPrefix.size(),close-rowPrefix.size());
        std::array<unsigned,4> key{};
        for(std::size_t i=0;i<key.size();++i){
            auto comma=fields.find(',');
            if((i+1<key.size())!=(comma!=std::string_view::npos))return fail("Invalid map key");
            auto n=number(fields.substr(0,comma));
            if(!n||*n>std::numeric_limits<unsigned>::max())return fail("Invalid map key value");
            key[i]=static_cast<unsigned>(*n);
            if(comma!=std::string_view::npos)fields.remove_prefix(comma+1);
        }
        if(key[0]>4095||key[1]>1048575)return fail("Invalid Linux device number");
        auto bytes=number(s.substr(close+2));if(!bytes||!*bytes)return fail("Invalid byte count");
        if(report.rows.size()>=4096||!keys.insert(key).second)return fail("Too many/duplicate map keys");
        if(*bytes>std::numeric_limits<U64>::max()-sum)return fail("Byte count overflow");
        sum+=*bytes;report.rows.push_back({key[0],key[1],key[2],key[3],*bytes});
    }
    if(in.bad()||!in.eof()||(in.fail()&&in.gcount()!=0))return fail("Input truncated or line too long");
    if(!start||!end||!total||sum>report.total)return fail("Missing markers/total or inconsistent byte counts");
    report.omitted=report.total-sum;
    std::sort(report.rows.begin(),report.rows.end(),[](const auto& a,const auto& b){return a.bytes>b.bytes;});
    return report;
}
}
