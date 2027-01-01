#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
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
#include <sys/socket.h>
#include <unistd.h>
using Socket=int;
static void closeSocket(Socket s){close(s);}
#endif

struct Peer { sockaddr_in address{}; std::uint32_t id=0; float x=0,y=0,z=0; };
int main(int argc,char**argv) {
  const int port=argc>1?std::stoi(argv[1]):27015;
#ifdef _WIN32
  WSADATA data{}; if(WSAStartup(MAKEWORD(2,2),&data)!=0){std::cerr<<"Winsock init failed\n";return 1;}
#endif
  Socket sock=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
#ifdef _WIN32
  if(sock==INVALID_SOCKET){std::cerr<<"socket failed\n";WSACleanup();return 1;}
#else
  if(sock<0){std::cerr<<"socket failed\n";return 1;}
#endif
  sockaddr_in local{}; local.sin_family=AF_INET; local.sin_addr.s_addr=htonl(INADDR_ANY); local.sin_port=htons(static_cast<std::uint16_t>(port));
  if(bind(sock,reinterpret_cast<sockaddr*>(&local),sizeof(local))<0){std::cerr<<"bind failed on port "<<port<<"\n";closeSocket(sock);return 1;}
  std::vector<Peer> peers; peers.reserve(30); std::uint32_t nextId=1;
  std::cout<<"WILD FRONTIER server listening on UDP "<<port<<" (30 slots)\n";
  char packet[256];
  for(;;) {
    sockaddr_in from{};
#ifdef _WIN32
    int fromLen=sizeof(from);
#else
    socklen_t fromLen=sizeof(from);
#endif
    const int n=static_cast<int>(recvfrom(sock,packet,sizeof(packet)-1,0,reinterpret_cast<sockaddr*>(&from),&fromLen));
    if(n<=0) continue; packet[n]='\0'; const std::string msg(packet);
    auto it=peers.begin(); for(;it!=peers.end();++it) if(it->address.sin_addr.s_addr==from.sin_addr.s_addr&&it->address.sin_port==from.sin_port) break;
    if(msg=="JOIN") {
      if(it==peers.end()&&peers.size()<30) { Peer p; p.address=from;p.id=nextId++;peers.push_back(p);it=peers.end()-1; }
      const std::string reply=it==peers.end()?"FULL":"WELCOME "+std::to_string(it->id);
      sendto(sock,reply.c_str(),static_cast<int>(reply.size()),0,reinterpret_cast<sockaddr*>(&from),fromLen);
    } else if(it!=peers.end()&&msg.rfind("MOVE ",0)==0) {
      float x,y,z; if(std::sscanf(msg.c_str()+5,"%f %f %f",&x,&y,&z)==3) { it->x=x;it->y=y;it->z=z; }
      std::string snapshot="STATE";
      for(const auto&p:peers) snapshot+=" "+std::to_string(p.id)+","+std::to_string(p.x)+","+std::to_string(p.y)+","+std::to_string(p.z);
      for(const auto&p:peers) sendto(sock,snapshot.c_str(),static_cast<int>(snapshot.size()),0,reinterpret_cast<const sockaddr*>(&p.address),sizeof(p.address));
    } else if(it!=peers.end()&&msg=="LEAVE") peers.erase(it);
  }
  closeSocket(sock);
#ifdef _WIN32
  WSACleanup();
#endif
  return 0;
}