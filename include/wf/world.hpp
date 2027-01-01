#pragma once
#include "wf/renderer.hpp"
#include <glm/glm.hpp>

namespace wf {
class World {
public:
  static float terrainHeight(float x, float z);
  void render(Renderer& renderer, const glm::vec3& playerPosition, float timeOfDay) const;
private:
  void tree(Renderer& renderer, float x, float z, float scale) const;
};
}