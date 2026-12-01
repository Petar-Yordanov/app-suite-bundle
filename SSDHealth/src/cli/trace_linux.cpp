#include "linux_trace_report.hpp"
#include <iostream>
#include <string_view>

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--help"){
        std::cout<<"ssdhealth_trace --block-report < bpftrace-output\n";return 0;
    }
    if(argc!=2||std::string_view(argv[1])!="--block-report"){
        std::cerr<<"Usage: ssdhealth_trace --block-report < bpftrace-output\n";return 2;
    }
    std::string error;auto report=ssd::parseLinuxTrace(std::cin,error);
    if(!report){std::cerr<<"Incomplete or invalid block trace: "<<error<<'\n';return 1;}
    std::cout<<"Observed block requests issued (not completion, not NAND wear)\n"
             <<"Total bytes: "<<report->total<<"; bytes not present in map: "<<report->omitted<<'\n'
             <<"Device major,Device minor,Issuing-context PID,Issuing-context TID,Bytes\n";
    for(const auto& row:report->rows)
        std::cout<<row.major<<','<<row.minor<<','<<row.pid<<','<<row.tid<<','<<row.bytes<<'\n';
    std::cout<<"May include kernel workers, retries and stacked devices. Numeric IDs may be reused. Not original process causality; capture losses may be unreported.\n";
    return report->omitted?3:0;
}
