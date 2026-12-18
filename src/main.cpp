#include "engine.hpp"
#include <iostream>
#include <sstream>
#include <thread>
#include <atomic>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <csignal>
Engine engine("scores.log");
std::atomic<int> active{0};
void serve(int fd){struct Guard{int fd;~Guard(){close(fd);--active;}} guard{fd}; timeval timeout{5,0}; setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout)); setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout)); std::string req; char buf[4096]; while(req.find("\r\n\r\n")==std::string::npos && req.size()<8192){auto n=recv(fd,buf,sizeof(buf),0);if(n<=0)return;req.append(buf,n);} std::istringstream in(req);std::string method,url,version;in>>method>>url>>version; std::string body,type="application/json",status="200 OK";
 try{if(method=="GET"&&url=="/"){std::ifstream f("frontend/index.html");if(!f)throw std::runtime_error("dashboard missing");body.assign(std::istreambuf_iterator<char>(f),{});type="text/html";}
 else if(method=="GET"&&url.rfind("/leaderboard",0)==0){size_t k=10;if(url.rfind("/leaderboard?limit=",0)==0)k=std::min<size_t>(100,std::stoull(url.substr(19)));body="[";size_t rank=0;for(auto p:engine.top(k)){if(rank)body+=",";body+="{\"rank\":"+std::to_string(++rank)+",\"id\":\""+p.id+"\",\"score\":"+std::to_string(p.score)+"}";}body+="]";}
 else if(method=="GET"&&url.rfind("/rank/",0)==0){auto r=engine.rank(url.substr(6));if(!r){status="404 Not Found";body="{\"error\":\"unknown player\"}";}else body="{\"rank\":"+std::to_string(r)+"}";}
 else if(method=="POST"&&url.rfind("/score/",0)==0){auto pos=url.find('/',7);if(pos==std::string::npos)throw std::invalid_argument("missing delta");auto raw=url.substr(pos+1);size_t used;auto delta=std::stoll(raw,&used);if(used!=raw.size())throw std::invalid_argument("invalid delta");auto s=engine.update(url.substr(7,pos-7),delta);body="{\"score\":"+std::to_string(s)+"}";}
 else{status="404 Not Found";body="{\"error\":\"unknown endpoint\"}";}}
 catch(const std::logic_error&){status="400 Bad Request";body="{\"error\":\"invalid input\"}";}catch(...){status="500 Internal Server Error";body="{\"error\":\"server failure\"}";}
 auto out="HTTP/1.1 "+status+"\r\nContent-Type: "+type+"\r\nContent-Length: "+std::to_string(body.size())+"\r\nConnection: close\r\n\r\n"+body;size_t sent=0;while(sent<out.size()){auto n=send(fd,out.data()+sent,out.size()-sent,0);if(n<=0)break;sent+=n;}}
int main(){signal(SIGPIPE,SIG_IGN);int s=socket(AF_INET,SOCK_STREAM,0),yes=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(8080);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);if(bind(s,(sockaddr*)&a,sizeof(a))||listen(s,64)){perror("server");return 1;}std::cout<<"Open http://localhost:8080"<<std::endl;while(true){int fd=accept(s,nullptr,nullptr);if(fd<0)continue;if(active>=64){close(fd);continue;}++active;std::thread(serve,fd).detach();}}
