#pragma once
#include "wf/renderer.hpp"
#include <glm/glm.hpp>

namespace wf {
class World {
public:
  void render(Renderer& renderer, const glm::vec3& playerPosition, float timeOfDay) const;
private:
  static float terrainHeight(float x, float z);
  void tree(Renderer& renderer, float x, float z, float scale) const;
};
}