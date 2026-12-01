// Offline analysis and explicitly requested bounded, memory-only live capture.
#include "trace_summary.hpp"
#include "trace_correlation.hpp"
#include <windows.h>
#include <evntrace.h>
#include <evntcons.h>
#include <tdh.h>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string_view>
#include <atomic>
#include <chrono>
#include <thread>
#include <cstddef>
#include <cwchar>

namespace {
constexpr GUID diskIoGuid{0x3d6fa8d4,0xfe05,0x11d0,{0x9d,0xda,0x00,0xc0,0x4f,0xd7,0xba,0x7c}};
constexpr GUID processGuid{0x3d6fa8d0,0xfe05,0x11d0,{0x9d,0xda,0x00,0xc0,0x4f,0xd7,0xba,0x7c}};
constexpr GUID threadGuid{0x3d6fa8d1,0xfe05,0x11d0,{0x9d,0xda,0x00,0xc0,0x4f,0xd7,0xba,0x7c}};
constexpr UCHAR writeOpcode=11;
struct State{
    ssd::TraceSummary data;
    ssd::TraceCorrelation correlation;
    ssd::U64 matching{},malformed{},missingThread{};
    ssd::U64 lifecycle{},initEvents{},badCorrelationRecords{};
    bool failed{false};
};
bool property(PEVENT_RECORD event,const wchar_t* name,void* value,ULONG capacity,ULONG& size){
    PROPERTY_DATA_DESCRIPTOR property{};
    property.PropertyName=reinterpret_cast<ULONGLONG>(name);
    property.ArrayIndex=std::numeric_limits<ULONG>::max();
    size=0;
    if(TdhGetPropertySize(event,0,nullptr,1,&property,&size)!=ERROR_SUCCESS||!size||size>capacity)return false;
    return TdhGetProperty(event,0,nullptr,1,&property,size,static_cast<PBYTE>(value))==ERROR_SUCCESS;
}
bool property32(PEVENT_RECORD event,const wchar_t* name,ULONG& value){
    ULONG size=0;return property(event,name,&value,sizeof(value),size)&&size==sizeof(value);
}
bool pointerProperty(PEVENT_RECORD event,const wchar_t* name,ssd::U64& value){
    ULONG size=0;value=0;
    return property(event,name,&value,sizeof(value),size)&&(size==4||size==8)&&value!=0;
}
VOID WINAPI record(PEVENT_RECORD event){
    auto& s=*static_cast<State*>(event->UserContext);
    if(s.failed)return;
    try{
        const auto& provider=event->EventHeader.ProviderId;
        const auto op=event->EventHeader.EventDescriptor.Opcode;
        const auto time=static_cast<ssd::U64>(event->EventHeader.TimeStamp.QuadPart);
        auto bad=[&]{++s.badCorrelationRecords;s.correlation.invalidate();};
        if(IsEqualGUID(provider,processGuid)&&(op==1||op==2||op==3||op==39)){
            ULONG pid=0;++s.lifecycle;
            if(!property32(event,L"ProcessId",pid)){bad();return;}
            if(op==1||op==3)s.correlation.processStart(time,pid);
            else s.correlation.processEnd(time,pid);
            return;
        }
        if(IsEqualGUID(provider,threadGuid)&&(op==1||op==2||op==3)){
            ULONG pid=0,tid=0;++s.lifecycle;
            if(!property32(event,L"ProcessId",pid)||!property32(event,L"TThreadId",tid)){bad();return;}
            if(op==1||op==3)s.correlation.threadStart(time,tid,pid);
            else s.correlation.threadEnd(time,tid,pid);
            return;
        }
        if(!IsEqualGUID(provider,diskIoGuid))return;
        if(op==12||op==13||op==15){
            ++s.initEvents;ssd::U64 irp=0;ULONG tid=0;
            if(!pointerProperty(event,L"Irp",irp)){bad();return;}
            if(!property32(event,L"IssuingThreadId",tid)||tid==std::numeric_limits<ULONG>::max())tid=0;
            s.correlation.begin(time,irp,tid,op==13);return;
        }
        if(op==10||op==14){
            ssd::U64 irp=0;if(pointerProperty(event,L"Irp",irp))s.correlation.retire(time,irp);else bad();
            return;
        }
        if(op!=writeOpcode)return;
        ++s.matching;
        ULONG disk=0,bytes=0,thread=0;ssd::U64 irp=0;
        if(!property32(event,L"DiskNumber",disk)||!property32(event,L"TransferSize",bytes)){++s.malformed;bad();return;}
        // Do not substitute the ETW header thread/PID: completion context can differ.
        if(!property32(event,L"IssuingThreadId",thread)||thread==0||thread==std::numeric_limits<ULONG>::max()){
            thread=0;++s.missingThread;
        }
        s.data.add(disk,thread,bytes);
        if(!pointerProperty(event,L"Irp",irp))bad();
        s.correlation.complete(time,irp,thread,disk,bytes);
    }catch(...){s.failed=true;}
}
int report(State& state,ssd::U64 eventsLost,ssd::U64 buffersLost){
    if(eventsLost||buffersLost)state.correlation.invalidate();
    std::cout<<"Observed classic DiskIo write transfer events (not NAND wear)\n"
             <<"Matching events: "<<state.matching<<"; undecodable: "<<state.malformed
             <<"; unknown issuing thread: "<<state.missingThread
             <<"; reported events lost: "<<eventsLost
             <<"; reported buffers lost: "<<buffersLost
             <<"; omitted events: "<<state.data.omittedEvents()<<"; omitted bytes: "<<state.data.omittedBytes()<<'\n';
    if(state.data.saturated())std::cout<<"WARNING: totals saturated at uint64 max.\n";
    if(!state.matching){std::cout<<"No matching records; trace may not contain compatible disk I/O events.\n";return 3;}
    std::cout<<"Disk number,Observed issuing TID (0=unknown),Transfer bytes,Events\n";
    for(const auto& row:state.data.rows())std::cout<<row.disk<<','<<row.thread<<','<<row.bytes<<','<<row.events<<'\n';
    std::cout<<"Raw numeric TIDs may be reused. Coverage depends on capture and ETW loss.\n"
             <<"Lifecycle records: "<<state.lifecycle<<"; I/O initiation records: "<<state.initEvents
             <<"; malformed correlation records: "<<state.badCorrelationRecords
             <<"; incomplete pending requests: "<<state.correlation.pending()<<'\n';
    if(!state.correlation.reliable()){
        std::cout<<"Process correlation withheld: loss, malformed records, ordering or tracking capacity invalidated attribution.\n";
    }else{
        std::cout<<"Disk number,Issuing PID (0=unknown),Capture-local process lifetime (0=unknown),Transfer bytes,Events\n";
        for(const auto& row:state.correlation.rows())std::cout<<row.disk<<','<<row.pid<<','<<row.lifetime<<','<<row.bytes<<','<<row.events<<'\n';
        std::cout<<"Correlation omitted events: "<<state.correlation.omittedEvents()<<"; omitted bytes: "<<state.correlation.omittedBytes()<<'\n';
        if(state.correlation.saturated())std::cout<<"WARNING: correlation totals saturated.\n";
        std::cout<<"Only matched write-init/complete IRPs with observed lifetimes are attributed; this is issuing context, not application causality or NAND wear.\n";
    }
    return state.malformed==state.matching?3:0;
}
int offline(const std::filesystem::path& file){
    std::error_code ec;
    if(!std::filesystem::is_regular_file(file,ec)){std::cerr<<"ETL must be an existing regular file.\n";return 2;}
    auto path=file.wstring();State state;EVENT_TRACE_LOGFILEW log{};
    log.LogFileName=path.data();log.ProcessTraceMode=PROCESS_TRACE_MODE_EVENT_RECORD;
    log.EventRecordCallback=record;log.Context=&state;
    const auto handle=OpenTraceW(&log);
    if(handle==INVALID_PROCESSTRACE_HANDLE){std::cerr<<"OpenTrace error "<<GetLastError()<<'\n';return 1;}
    auto active=handle;const auto result=ProcessTrace(&active,1,nullptr,nullptr);CloseTrace(handle);
    if(result!=ERROR_SUCCESS||state.failed){std::cerr<<"Incomplete ETL read (error "<<result<<"). No complete summary available.\n";return 1;}
    return report(state,log.LogfileHeader.EventsLost,log.LogfileHeader.BuffersLost);
}
struct PropertyBuffer{
    EVENT_TRACE_PROPERTIES value{};
    wchar_t name[128]{};
    PropertyBuffer(){
        value.Wnode.BufferSize=sizeof(*this);value.Wnode.Flags=WNODE_FLAG_TRACED_GUID;
        value.LoggerNameOffset=offsetof(PropertyBuffer,name);
    }
};
struct Session{
    TRACEHANDLE handle{};bool owned{false};
    ~Session(){if(owned){PropertyBuffer p;ControlTraceW(handle,nullptr,&p.value,EVENT_TRACE_CONTROL_STOP);}}
    ULONG stop(PropertyBuffer& p){
        const auto status=ControlTraceW(handle,nullptr,&p.value,EVENT_TRACE_CONTROL_STOP);
        if(status==ERROR_SUCCESS||status==ERROR_WMI_INSTANCE_NOT_FOUND)owned=false;
        return status;
    }
};
std::atomic_bool cancelled{false};
BOOL WINAPI consoleSignal(DWORD type){
    if(type==CTRL_C_EVENT||type==CTRL_BREAK_EVENT){cancelled.store(true);return TRUE;}
    return FALSE;
}
struct ConsoleHandler{
    bool installed{SetConsoleCtrlHandler(consoleSignal,TRUE)!=FALSE};
    ~ConsoleHandler(){if(installed)SetConsoleCtrlHandler(consoleSignal,FALSE);}
};
int live(unsigned seconds){
    ConsoleHandler handler;
    if(!handler.installed){std::cerr<<"Cannot install Ctrl+C cleanup handler.\n";return 1;}
    auto name=L"SSDHealth-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    PropertyBuffer p;auto& props=p.value;
    props.Wnode.ClientContext=1; // QPC, converted timestamps by ProcessTrace
    props.LogFileMode=EVENT_TRACE_REAL_TIME_MODE|EVENT_TRACE_SYSTEM_LOGGER_MODE;
    props.EnableFlags=EVENT_TRACE_FLAG_PROCESS|EVENT_TRACE_FLAG_THREAD|EVENT_TRACE_FLAG_DISK_IO|EVENT_TRACE_FLAG_DISK_IO_INIT;
    props.BufferSize=64;props.MinimumBuffers=4;props.MaximumBuffers=64;props.FlushTimer=1;
    Session session;auto status=StartTraceW(&session.handle,name.c_str(),&props);
    if(status!=ERROR_SUCCESS){
        std::cerr<<"StartTrace error "<<status<<". Requires kernel trace permission; no automatic elevation or existing session takeover.\n";return 1;
    }
    session.owned=true;
    State state;EVENT_TRACE_LOGFILEW log{};
    log.LoggerName=name.data();log.ProcessTraceMode=PROCESS_TRACE_MODE_REAL_TIME|PROCESS_TRACE_MODE_EVENT_RECORD;
    log.EventRecordCallback=record;log.Context=&state;
    auto consumer=OpenTraceW(&log);
    if(consumer==INVALID_PROCESSTRACE_HANDLE){std::cerr<<"OpenTrace error "<<GetLastError()<<'\n';return 1;}
    ULONG result=ERROR_SUCCESS;std::atomic_bool done{false};
    try{
        std::thread worker([&]{auto active=consumer;result=ProcessTrace(&active,1,nullptr,nullptr);done.store(true);});
        std::cerr<<"Collecting memory-only disk/process/thread events for "<<seconds<<" seconds (Ctrl+C stops).\n";
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(seconds);
        while(!cancelled.load()&&!done.load()&&std::chrono::steady_clock::now()<deadline)
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        PropertyBuffer stopped;status=session.stop(stopped);
        if(status!=ERROR_SUCCESS)CloseTrace(consumer);
        worker.join();
        if(status==ERROR_SUCCESS)CloseTrace(consumer);
        if(status!=ERROR_SUCCESS||result!=ERROR_SUCCESS||state.failed){
            std::cerr<<"Live trace incomplete; stop="<<status<<" consumer="<<result<<". Check owned session "<<std::string(name.begin(),name.end())<<" if cleanup failed.\n";return 1;
        }
        return report(state,stopped.value.EventsLost,ssd::U64(stopped.value.RealTimeBuffersLost)+stopped.value.LogBuffersLost);
    }catch(...){CloseTrace(consumer);throw;}
}
}
int wmain(int argc,wchar_t** argv){
    try{
        if(argc==2&&std::wstring_view(argv[1])==L"--help"){
            std::cout<<"ssdhealth_trace --etl <file> | --live <seconds 1..60>\n";return 0;
        }
        if(argc==3&&std::wstring_view(argv[1])==L"--etl")return offline(argv[2]);
        if(argc==3&&std::wstring_view(argv[1])==L"--live"){
            unsigned n=0;bool valid=true;
            for(wchar_t c:std::wstring_view(argv[2])){
                if(c<L'0'||c>L'9'||n>60){valid=false;break;}n=n*10+unsigned(c-L'0');
            }
            if(valid&&n>=1&&n<=60)return live(n);
        }
        std::cerr<<"Usage: ssdhealth_trace --etl <file> | --live <seconds 1..60>\n";return 2;
    }catch(const std::exception& e){std::cerr<<"Trace failed: "<<e.what()<<'\n';return 1;}
}
