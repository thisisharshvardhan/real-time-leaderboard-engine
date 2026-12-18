#pragma once
#include <map>
#include <set>
#include <mutex>
#include <vector>
#include <string>
#include <stdexcept>
#include <fstream>
#include <iomanip>
#include <limits>
struct Player { std::string id; long long score; };
class Engine {
 std::mutex mu; std::map<std::string,long long> scores; std::set<std::pair<long long,std::string>> order; std::string path;
 void apply(const std::string& id,long long s){ auto it=scores.find(id); if(it!=scores.end()) order.erase({-it->second,id}); scores[id]=s; order.insert({-s,id}); }
public:
 explicit Engine(std::string p):path(std::move(p)){std::ifstream f(path); std::string id; long long s; while(f>>std::quoted(id)>>s) {if(s<0) throw std::runtime_error("invalid journal"); apply(id,s);} }
 long long update(const std::string& id,long long delta){std::lock_guard<std::mutex> l(mu); if(id.empty()||id.size()>64||id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos) throw std::invalid_argument("invalid player ID"); auto it=scores.find(id); long long old=it==scores.end()?0:it->second; if(delta < -old || delta > std::numeric_limits<long long>::max()-old) throw std::invalid_argument("score out of range"); long long s=old+delta; std::ofstream f(path,std::ios::app); f<<std::quoted(id)<<' '<<s<<'\n'; f.flush(); if(!f) throw std::runtime_error("journal write failed"); apply(id,s); return s; }
 std::vector<Player> top(size_t k){std::lock_guard<std::mutex> l(mu); std::vector<Player> v; for(auto& x:order){if(v.size()==k)break; v.push_back({x.second,-x.first});}return v;}
 size_t rank(const std::string& id){std::lock_guard<std::mutex> l(mu); auto it=scores.find(id); if(it==scores.end())return 0; return 1+std::distance(order.begin(),order.find({-it->second,id}));}
};
