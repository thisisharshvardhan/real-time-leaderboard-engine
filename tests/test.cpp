#include "../src/engine.hpp"
#include <cassert>
#include <cstdio>
#include <thread>
int main(){const char* p="test-scores.log";std::remove(p);{Engine e(p);e.update("alice",10);e.update("bob",20);assert(e.rank("bob")==1);e.update("alice",10);assert(e.rank("alice")==1);std::vector<std::thread> t;for(int i=0;i<4;i++)t.emplace_back([&]{for(int j=0;j<100;j++)e.update("bob",1);});for(auto& x:t)x.join();assert(e.top(1)[0].score==420);assert(e.rank("missing")==0);try{e.update("bob",-421);assert(false);}catch(const std::invalid_argument&){} }{Engine e(p);assert(e.top(1)[0].score==420);}std::remove(p);}
