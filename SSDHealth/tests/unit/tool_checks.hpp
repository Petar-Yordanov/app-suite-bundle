#pragma once
#include "tool.hpp"
#include <filesystem>
#include <string>
inline void checkToolExecution(){
    using namespace ssd;
    CHECK(findExecutable("../sh").empty());
    CHECK(!runTool("sh",{"-c","echo unsafe"}).launched);
    CHECK(!runTool("/bin/sh",{"-c","echo x"},0).launched);
    CHECK(!runTool("/bin/sh",{"-c","echo x"},1000,0).launched);
#ifndef _WIN32
    auto sh=findExecutable("sh");
    CHECK(!sh.empty());
    if(!sh.empty()){
        CHECK(std::filesystem::path(sh).is_absolute());
        auto normal=runTool(sh,{"-c","printf 'hello'"},2000,64);
        CHECK(normal.launched && !normal.timedOut && normal.exitCode==0 && normal.output=="hello");
        auto overflow=runTool(sh,{"-c","printf '123456789'"},2000,4);
        CHECK(overflow.launched && overflow.error=="Output exceeds cap");
        auto timeout=runTool(sh,{"-c","sleep 2"},100,64);
        CHECK(timeout.launched && timeout.timedOut);
    }
#endif
}
