#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib,"ws2_32.lib")
using Socket=SOCKET;
static void closeSocket(Socket s){closesocket(s);}
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket=int;
static void closeSocket(Socket s){close(s);}
#endif

namespace {
using Clock=std::chrono::steady_clock;
constexpr std::size_t kMaxPlayers=30;
constexpr auto kPeerTimeout=std::chrono::seconds(15);
struct Peer {
  sockaddr_in address{};
  std::uint32_t id=0;
  float x=0,y=0,z=0;
  bool hasPosition=false;
  Clock::time_point lastSeen=Clock::now();
};
bool sameAddress(const sockaddr_in& a,const sockaddr_in& b) {
  return a.sin_addr.s_addr==b.sin_addr.s_addr&&a.sin_port==b.sin_port;
}
void sendText(Socket sock,const std::string& text,const sockaddr_in& to) {
  sendto(sock,text.c_str(),static_cast<int>(text.size()),0,
         reinterpret_cast<const sockaddr*>(&to),sizeof(to));
}
}
int main(int argc,char**argv) {
  const int port=argc>1?std::stoi(argv[1]):27015;
  if(port<1||port>65535){std::cerr<<"Invalid UDP port\n";return 2;}
#ifdef _WIN32
  WSADATA data{};
  if(WSAStartup(MAKEWORD(2,2),&data)!=0){std::cerr<<"Winsock init failed\n";return 1;}
#endif
  Socket sock=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
#ifdef _WIN32
  if(sock==INVALID_SOCKET){std::cerr<<"socket failed\n";WSACleanup();return 1;}
#else
  if(sock<0){std::cerr<<"socket failed\n";return 1;}
#endif
  sockaddr_in local{};
  local.sin_family=AF_INET;
  local.sin_addr.s_addr=htonl(INADDR_ANY);
  local.sin_port=htons(static_cast<std::uint16_t>(port));
  if(bind(sock,reinterpret_cast<sockaddr*>(&local),sizeof(local))<0){
    std::cerr<<"bind failed on port "<<port<<"\n";
    closeSocket(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 1;
  }
  std::vector<Peer> peers;
  peers.reserve(kMaxPlayers);
  std::uint32_t nextId=1;
  std::cout<<"WILD FRONTIER server listening on UDP "<<port<<" (30 slots)\n";
  char packet[256];
  for(;;) {
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(sock,&readSet);
    timeval wait{1,0};
#ifdef _WIN32
    const int ready=select(0,&readSet,nullptr,nullptr,&wait);
#else
    const int ready=select(sock+1,&readSet,nullptr,nullptr,&wait);
#endif
    const auto now=Clock::now();
    peers.erase(std::remove_if(peers.begin(),peers.end(),[&](const Peer& p){
      return now-p.lastSeen>kPeerTimeout;
    }),peers.end());
    if(ready<=0) continue;

    sockaddr_in from{};
#ifdef _WIN32
    int fromLen=sizeof(from);
#else
    socklen_t fromLen=sizeof(from);
#endif
    const int n=static_cast<int>(recvfrom(sock,packet,sizeof(packet)-1,0,
      reinterpret_cast<sockaddr*>(&from),&fromLen));
    if(n<=0) continue;
    packet[n]='\0';
    const std::string msg(packet);
    auto it=std::find_if(peers.begin(),peers.end(),[&](const Peer& p){
      return sameAddress(p.address,from);
    });
    if(msg=="JOIN") {
      if(it==peers.end()&&peers.size()<kMaxPlayers) {
        Peer p;
        p.address=from;
        p.id=nextId++;
        p.lastSeen=now;
        peers.push_back(p);
        it=peers.end()-1;
      }
      sendText(sock,it==peers.end()?"FULL":"WELCOME "+std::to_string(it->id),from);
    } else if(it!=peers.end()&&msg=="LEAVE") {
      peers.erase(it);
    } else if(it!=peers.end()&&msg.rfind("MOVE ",0)==0) {
      float x=0,y=0,z=0;
      int consumed=0;
      const bool parsed=std::sscanf(msg.c_str()+5,"%f %f %f %n",
                                    &x,&y,&z,&consumed)==3;
      const bool noTrailingData=parsed&&msg[5+consumed]=='\0';
      if(noTrailingData&&std::isfinite(x)&&
         std::isfinite(y)&&std::isfinite(z)) {
        x=std::clamp(x,-100000.0f,100000.0f);
        y=std::clamp(y,-100000.0f,100000.0f);
        z=std::clamp(z,-100000.0f,100000.0f);
        if(it->hasPosition) {
          const float dx=x-it->x,dy=y-it->y,dz=z-it->z;
          const float distanceSquared=dx*dx+dy*dy+dz*dz;
          const float elapsed=std::chrono::duration<float>(now-it->lastSeen).count();
          const float maxDistance=2.0f+18.0f*std::clamp(elapsed,0.0f,1.0f);
          if(distanceSquared>maxDistance*maxDistance) continue;
        }
        it->x=x; it->y=y; it->z=z;
        it->hasPosition=true;
        it->lastSeen=now;
        std::string snapshot="STATE";
        for(const auto& p:peers)
          snapshot+=" "+std::to_string(p.id)+","+std::to_string(p.x)+","+
                    std::to_string(p.y)+","+std::to_string(p.z);
        for(const auto& p:peers) sendText(sock,snapshot,p.address);
      }
    }
  }
  closeSocket(sock);
#ifdef _WIN32
  WSACleanup();
#endif
  return 0;
}
