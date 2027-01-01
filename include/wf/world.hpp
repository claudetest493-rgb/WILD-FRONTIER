#pragma once
#include "wf/renderer.hpp"
#include <glm/glm.hpp>
#include <array>

namespace wf {
class World {
public:
  static float terrainHeight(float x, float z);
  void updateObjectives(const glm::vec3& playerPosition);
  int collectedShards() const { return collected_; }
  bool missionComplete() const { return collected_ == static_cast<int>(shards_.size()); }
  void render(Renderer& renderer, const glm::vec3& playerPosition, float timeOfDay) const;
private:
  void tree(Renderer& renderer, float x, float z, float scale) const;
  std::array<glm::vec2,3> shards_{{{18.0f,12.0f},{-24.0f,-15.0f},{35.0f,-32.0f}}};
  std::array<bool,3> shardTaken_{{false,false,false}};
  int collected_ = 0;
};
}