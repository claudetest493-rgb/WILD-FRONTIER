#include "wf/network.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#ifndef _WIN32
#include <fcntl.h>
#endif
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
struct NetworkClient::Impl {
  Socket socketHandle{};
  sockaddr_in server{};
  bool valid=false;
#ifdef _WIN32
  bool winsockStarted=false;
#endif
};

NetworkClient::NetworkClient():impl_(new Impl{}) {}

NetworkClient::~NetworkClient() {
  if(impl_) {
    if(impl_->valid) {
      const char leave[]="LEAVE";
      sendto(impl_->socketHandle,leave,sizeof(leave)-1,0,
             reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server));
#ifdef _WIN32
      closesocket(impl_->socketHandle);
#else
      close(impl_->socketHandle);
#endif
    }
#ifdef _WIN32
    if(impl_->winsockStarted) WSACleanup();
#endif
    delete impl_;
  }
}

bool NetworkClient::connectTo(const std::string& host,int port) {
  if(!impl_||impl_->valid||host.empty()||port<1||port>65535) return false;
#ifdef _WIN32
  WSADATA data{};
  if(WSAStartup(MAKEWORD(2,2),&data)!=0) return false;
  impl_->winsockStarted=true;
#endif
  impl_->socketHandle=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
#ifdef _WIN32
  if(impl_->socketHandle==INVALID_SOCKET) return false;
#else
  if(impl_->socketHandle<0) return false;
#endif
  impl_->server.sin_family=AF_INET;
  impl_->server.sin_port=htons(static_cast<std::uint16_t>(port));
  if(inet_pton(AF_INET,host.c_str(),&impl_->server.sin_addr)!=1) {
    addrinfo hints{};
    hints.ai_family=AF_INET;
    hints.ai_socktype=SOCK_DGRAM;
    addrinfo* result=nullptr;
    if(getaddrinfo(host.c_str(),nullptr,&hints,&result)!=0||!result) {
#ifdef _WIN32
      closesocket(impl_->socketHandle);
#else
      close(impl_->socketHandle);
#endif
      return false;
    }
    impl_->server.sin_addr=reinterpret_cast<sockaddr_in*>(result->ai_addr)->sin_addr;
    freeaddrinfo(result);
  }
#ifdef _WIN32
  u_long mode=1;
  if(ioctlsocket(impl_->socketHandle,FIONBIO,&mode)!=0) {
    closesocket(impl_->socketHandle);
    return false;
  }
#else
  const int flags=fcntl(impl_->socketHandle,F_GETFL,0);
  if(flags<0||fcntl(impl_->socketHandle,F_SETFL,flags|O_NONBLOCK)<0) {
    close(impl_->socketHandle);
    return false;
  }
#endif
  impl_->valid=true;
  const char join[]="JOIN";
  sendto(impl_->socketHandle,join,sizeof(join)-1,0,
         reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server));
  sendTimer_=0.0f;
  responseTimer_=0.0f;
  serverFull_=false;
  return true;
}

void NetworkClient::update(const glm::vec3& p,float dt) {
  if(!impl_||!impl_->valid) return;
  dt=std::clamp(dt,0.0f,0.25f);
  sendTimer_+=dt;
  if(connected_) responseTimer_+=dt;
  if(connected_&&responseTimer_>4.0f) {
    connected_=false;
    playerId_=0;
    remote_.clear();
    sendTimer_=1.0f;
  }
  if(!connected_&&!serverFull_&&sendTimer_>=1.0f) {
    const char join[]="JOIN";
    sendto(impl_->socketHandle,join,sizeof(join)-1,0,
           reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server));
    sendTimer_=0.0f;
  }
  for(auto& player:remote_) {
    const float blend=1.0f-std::exp(-12.0f*dt);
    player.position+= (player.targetPosition-player.position)*blend;
  }
  if(connected_&&sendTimer_>=0.05f) {
    sendTimer_=0.0f;
    char outgoing[128];
    std::snprintf(outgoing,sizeof(outgoing),"MOVE %.3f %.3f %.3f",p.x,p.y,p.z);
    sendto(impl_->socketHandle,outgoing,static_cast<int>(std::strlen(outgoing)),0,
           reinterpret_cast<sockaddr*>(&impl_->server),sizeof(impl_->server));
  }

  char packet[2048];
  for(int count=0;count<8;++count) {
    const int n=static_cast<int>(recvfrom(impl_->socketHandle,packet,sizeof(packet)-1,0,nullptr,nullptr));
    if(n<=0) break;
    packet[n]='\0';
    const std::string msg(packet);
    if(msg=="FULL") {
      connected_=false;
      playerId_=0;
      serverFull_=true;
      responseTimer_=0.0f;
      continue;
    }
    if(msg.rfind("WELCOME ",0)==0) {
      const auto id=static_cast<std::uint32_t>(std::strtoul(msg.c_str()+8,nullptr,10));
      if(id!=0) {
        playerId_=id;
        connected_=true;
        serverFull_=false;
        responseTimer_=0.0f;
        sendTimer_=0.05f;
      }
      continue;
    }
    if(msg.rfind("STATE",0)==0) {
      responseTimer_=0.0f;
      std::vector<RemotePlayer> updated;
      std::istringstream stream(msg.substr(6));
      std::string item;
      while(stream>>item) {
        unsigned id=0;
        float x=0,y=0,z=0;
        if(std::sscanf(item.c_str(),"%u,%f,%f,%f",&id,&x,&y,&z)==4&&
           id!=playerId_&&id!=0&&std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z)) {
          const glm::vec3 target{x,y,z};
          const auto previous=std::find_if(remote_.begin(),remote_.end(),
            [id](const RemotePlayer& player){return player.id==id;});
          if(previous==remote_.end()) updated.push_back({id,target,target});
          else updated.push_back({id,previous->position,target});
        }
      }
      remote_=std::move(updated);
    }
  }
}
}
