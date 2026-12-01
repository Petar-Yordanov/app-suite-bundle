#include "tool.hpp"
#include <filesystem>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <algorithm>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#endif
namespace ssd {
std::string findExecutable(const std::string& name){
    if(name.find('/')!=std::string::npos||name.find('\\')!=std::string::npos)return {};
    auto env=std::getenv("PATH");if(!env)return {};
#ifdef _WIN32
    const char delimiter=';';const std::string suffix=".exe";
#else
    const char delimiter=':';const std::string suffix="";
#endif
    std::string path=env;std::size_t start=0;
    while(start<=path.size()){
        std::size_t end=path.find(delimiter,start);if(end==std::string::npos)end=path.size();
        auto item=path.substr(start,end-start);if(!item.empty()){
            auto file=(std::filesystem::path(item)/(name+suffix));
            std::error_code ec;
            if(std::filesystem::is_regular_file(file,ec)){
#ifdef _WIN32
                return std::filesystem::absolute(file,ec).string();
#else
                if(access(file.c_str(),X_OK)==0)return std::filesystem::absolute(file,ec).string();
#endif
            }
        }
        if(end==path.size())break;
        start=end+1;
    }
    return {};
}
#ifdef _WIN32
namespace {
std::wstring wide(const std::string& s){ if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);if(n<=0)return {};std::wstring r(n,0);MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,r.data(),n);r.pop_back();return r; }
std::wstring quote(const std::wstring& value){
    std::wstring o=L"\"";std::size_t bs=0;
    for(wchar_t c:value){if(c==L'\\'){++bs;continue;}if(c==L'"'){o.append(bs*2+1,L'\\');o+=c;bs=0;continue;}o.append(bs,L'\\');bs=0;o+=c;}
    o.append(bs*2,L'\\');o+=L'"';return o;
}
}
ToolResult runTool(const std::string& exe,const std::vector<std::string>& args,int timeoutMs,std::size_t maxOutput){
    ToolResult out;
    // Never allow a caller to invoke a relative executable through a mutable
    // working directory or PATH. findExecutable() returns absolute paths.
    if(exe.empty() || !std::filesystem::path(exe).is_absolute()){
        out.error="Executable must be an absolute path";return out;
    }
    if(timeoutMs<=0 || maxOutput==0){out.error="Invalid execution limits";return out;}
    SECURITY_ATTRIBUTES sec{sizeof(sec),nullptr,TRUE};HANDLE rd=nullptr,wr=nullptr;
    if(!CreatePipe(&rd,&wr,&sec,0)){out.error="CreatePipe failed";return out;}
    SetHandleInformation(rd,HANDLE_FLAG_INHERIT,0);
    STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;si.hStdOutput=wr;si.hStdError=wr;si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi{};auto wexe=wide(exe);std::wstring command=quote(wexe);
    for(const auto& a:args)command+=L" "+quote(wide(a));
    std::vector<wchar_t> mutableCmd(command.begin(),command.end());mutableCmd.push_back(0);
    BOOL started=CreateProcessW(wexe.c_str(),mutableCmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
    CloseHandle(wr);if(!started){CloseHandle(rd);out.error="CreateProcessW failed";return out;}
    out.launched=true;auto began=std::chrono::steady_clock::now();bool exited=false;
    for(;;){
        DWORD available=0;if(!PeekNamedPipe(rd,nullptr,0,nullptr,&available,nullptr))break;
        if(available){char buf[8192];DWORD count=0;DWORD want=std::min<DWORD>(available,sizeof(buf));
            if(!ReadFile(rd,buf,want,&count,nullptr)||!count)break;
            if(out.output.size()+count>maxOutput){out.error="Output exceeds cap";break;}out.output.append(buf,count);
        }
        if(WaitForSingleObject(pi.hProcess,0)==WAIT_OBJECT_0){exited=true;if(!available)break;}
        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-began).count()>timeoutMs){out.timedOut=true;break;}
        Sleep(15);
    }
    if(!exited){TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,1000);}
    DWORD exit=0;GetExitCodeProcess(pi.hProcess,&exit);out.exitCode=static_cast<int>(exit);
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);CloseHandle(rd);return out;
}
#else
ToolResult runTool(const std::string& exe,const std::vector<std::string>& args,int timeoutMs,std::size_t maxOutput){
    ToolResult out;
    // Never allow a caller to invoke a relative executable through a mutable
    // working directory or PATH. findExecutable() returns absolute paths.
    if(exe.empty() || !std::filesystem::path(exe).is_absolute()){
        out.error="Executable must be an absolute path";return out;
    }
    if(timeoutMs<=0 || maxOutput==0){out.error="Invalid execution limits";return out;}int fd[2];if(pipe(fd)!=0){out.error="pipe failed";return out;}
    pid_t child=fork();
    if(child<0){close(fd[0]);close(fd[1]);out.error="fork failed";return out;}
    if(child==0){
        setpgid(0,0);
        close(fd[0]);dup2(fd[1],STDOUT_FILENO);dup2(fd[1],STDERR_FILENO);close(fd[1]);
        std::vector<char*> argv;argv.push_back(const_cast<char*>(exe.c_str()));
        for(const auto& a:args)argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);
        execv(exe.c_str(),argv.data());_exit(127);
    }
    out.launched=true;close(fd[1]);fcntl(fd[0],F_SETFL,fcntl(fd[0],F_GETFL,0)|O_NONBLOCK);
    auto began=std::chrono::steady_clock::now();bool exited=false,pipeOpen=true;int status=0;
    while(pipeOpen||!exited){
        if(pipeOpen){char buf[8192];ssize_t n=read(fd[0],buf,sizeof(buf));
            if(n>0){if(out.output.size()+static_cast<std::size_t>(n)>maxOutput){out.error="Output exceeds cap";break;}out.output.append(buf,n);}
            else if(n==0)pipeOpen=false;
            else if(errno!=EAGAIN&&errno!=EINTR)pipeOpen=false;
        }
        if(!exited){pid_t w=waitpid(child,&status,WNOHANG);if(w==child)exited=true;else if(w<0){exited=true;out.error="waitpid failed";}}
        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-began).count()>timeoutMs){out.timedOut=true;break;}
        if(pipeOpen||!exited)std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if(out.timedOut || !out.error.empty()){
        // Child may have spawned descendants that inherited stdout. Terminate
        // the isolated process group; never signal the GUI's process group.
        kill(-child,SIGKILL);
    }
    if(!exited){kill(child,SIGKILL);waitpid(child,&status,0);}
    close(fd[0]);if(WIFEXITED(status))out.exitCode=WEXITSTATUS(status);else if(WIFSIGNALED(status))out.exitCode=128+WTERMSIG(status);
    return out;
}
#endif
}
