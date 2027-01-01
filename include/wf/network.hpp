#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>
namespace wf {
struct RemotePlayer { std::uint32_t id=0; glm::vec3 position{0.0f}; glm::vec3 targetPosition{0.0f}; };
class NetworkClient {
public:
  NetworkClient();
  ~NetworkClient();
  bool connectTo(const std::string& host,int port=27015);
  void update(const glm::vec3& position,float dt);
  bool connected() const { return connected_; }
  bool serverFull() const { return serverFull_; }
  std::uint32_t playerId() const { return playerId_; }
  const std::vector<RemotePlayer>& remotePlayers() const { return remote_; }
private:
  struct Impl;
  Impl* impl_=nullptr;
  bool connected_=false;
  bool serverFull_=false;
  std::uint32_t playerId_=0;
  float sendTimer_=0.0f;
  float responseTimer_=0.0f;
  std::vector<RemotePlayer> remote_;
};
}