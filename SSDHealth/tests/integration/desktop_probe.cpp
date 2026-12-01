#include <iostream>
#include <chrono>
#ifdef __linux__
#include <unistd.h>
#include <sys/wait.h>
#endif
int passed=0,failed=0;
#define CHECK(test) do {if(!(test)){std::cerr<<"FAIL "<<__LINE__<<" "<<#test<<'\n';++failed;}else ++passed;}while(false)
#include "../unit/desktop_checks.hpp"
int main(){
    checkDesktopPolicies();
#ifdef __linux__
    // A real child holds the lock and exits without running destructors.
    const auto dir=std::filesystem::temp_directory_path()/("ssdhealth-lock-process-"+std::to_string(getpid()));
    const bool created=std::filesystem::create_directory(dir);CHECK(created);if(!created)return 1;
    int ready[2],stop[2];
    if(pipe(ready)==0&&pipe(stop)==0){
        const auto child=fork();
        if(child==0){
            close(ready[0]);close(stop[1]);
            try{ssd::CollectorLock lock(dir);char mark='1';if(write(ready[1],&mark,1)!=1)_exit(2);if(read(stop[0],&mark,1)!=1)_exit(3);_exit(0);}
            catch(...){_exit(4);}
        }
        close(ready[1]);close(stop[0]);
        if(child>0){
            char mark=0;const auto acquired=read(ready[0],&mark,1)==1&&mark=='1';CHECK(acquired);
            if(acquired){
                bool rejected=false;try{ssd::CollectorLock competing(dir);}catch(const std::exception&){rejected=true;}
                CHECK(rejected);CHECK(write(stop[1],&mark,1)==1);
            }
            close(ready[0]);close(stop[1]);int status=0;
            CHECK(waitpid(child,&status,0)==child&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
            bool reacquired=false;try{ssd::CollectorLock recovered(dir);reacquired=true;}catch(...){}
            CHECK(reacquired);
        }else{CHECK(false);close(ready[0]);close(stop[1]);}
    }else CHECK(false);
    std::filesystem::remove_all(dir);
#endif
    std::cout<<"Desktop policy and collector checks: "<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
