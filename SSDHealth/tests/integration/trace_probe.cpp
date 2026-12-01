#include <iostream>
int passed=0,failed=0;
#define CHECK(test) do {if(!(test)){std::cerr<<"FAIL "<<__LINE__<<" "<<#test<<'\n';++failed;}else ++passed;}while(false)
#include "../unit/trace_checks.hpp"
int main(){checkTracing();std::cout<<"Trace checks: "<<passed<<" passed, "<<failed<<" failed\n";return failed?1:0;}
