#include "wf/network.hpp"
#include <cstdio>
#include <cstdlib>
#ifndef _WIN32
#include <fcntl.h>
#endif
#include <cstring>
#include <sstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
using Socket=SOCKET;
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket=int;
#endif
namespace wf {
struct NetworkClient::Impl { Socket socketHandle{}; sockaddr_in server{}; bool valid=false; };
NetworkClient::NetworkClient():impl_(new Impl{}) {}
NetworkClient::~NetworkClient(){
  if(impl_&&impl_->valid){
    const char leave[]="LEAVE";
    sendto(impl_->socketHandle,leave,sizeof(leave)-1,0,reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server));
#ifdef _WIN32
    closesocket(impl_->socketHandle); WSACleanup();
#else
    close(impl_->socketHandle);
#endif
  }
  delete impl_;
}
bool NetworkClient::connectTo(const std::string& host,int port) {
#ifdef _WIN32
  WSADATA data{}; if(WSAStartup(MAKEWORD(2,2),&data)!=0) return false;
#endif
  impl_->socketHandle=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
#ifdef _WIN32
  if(impl_->socketHandle==INVALID_SOCKET) return false;
#else
  if(impl_->socketHandle<0) return false;
#endif
  impl_->server.sin_family=AF_INET; impl_->server.sin_port=htons(static_cast<std::uint16_t>(port));
  if(inet_pton(AF_INET,host.c_str(),&impl_->server.sin_addr)!=1) {
    addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_DGRAM;addrinfo* result=nullptr;
    if(getaddrinfo(host.c_str(),nullptr,&hints,&result)!=0||!result) return false;
    impl_->server.sin_addr=reinterpret_cast<sockaddr_in*>(result->ai_addr)->sin_addr;freeaddrinfo(result);
  }
#ifdef _WIN32
  u_long mode=1;ioctlsocket(impl_->socketHandle,FIONBIO,&mode);
#else
  const int flags=fcntl(impl_->socketHandle,F_GETFL,0);fcntl(impl_->socketHandle,F_SETFL,flags|O_NONBLOCK);
#endif
  impl_->valid=true;
  const char join[]="JOIN";sendto(impl_->socketHandle,join,sizeof(join)-1,0,reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server));
  return true;
}
void NetworkClient::update(const glm::vec3& p,float dt) {
  if(!impl_->valid)return;
  sendTimer_+=dt;
  if(!connected_&&sendTimer_>=1.0f) { const char join[]="JOIN"; sendto(impl_->socketHandle,join,sizeof(join)-1,0,reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server)); sendTimer_=0.0f; }
  if(connected_&&sendTimer_>=0.05f) {
    sendTimer_=0.0f;char packet[128];
    std::snprintf(packet,sizeof(packet),"MOVE %.3f %.3f %.3f",p.x,p.y,p.z);
    sendto(impl_->socketHandle,packet,static_cast<int>(std::strlen(packet)),0,reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server));
  }
  char packet[2048];
  for(int count=0;count<8;++count) {
    const int n=static_cast<int>(recvfrom(impl_->socketHandle,packet,sizeof(packet)-1,0,nullptr,nullptr));
    if(n<=0)break;packet[n]='\0';std::string msg(packet);
    if(msg.rfind("WELCOME ",0)==0){playerId_=static_cast<std::uint32_t>(std::strtoul(msg.c_str()+8,nullptr,10));connected_=playerId_!=0;continue;}
    if(msg.rfind("STATE",0)==0) {
      remote_.clear();std::istringstream stream(msg.substr(6));std::string item;
      while(stream>>item){unsigned id=0;float x=0,y=0,z=0;if(std::sscanf(item.c_str(),"%u,%f,%f,%f",&id,&x,&y,&z)==4&&id!=playerId_)remote_.push_back({id,{x,y,z}});}
    }
  }
}
}