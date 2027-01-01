#pragma once
#include <glm/glm.hpp>
#include "wf/input.hpp"
struct GLFWwindow;
namespace wf {
class Player {
public:
  void update(GLFWwindow* window,float dt,float cameraYaw);
  void update(const InputState& input,float dt,float cameraYaw);
  glm::vec3 position() const { return position_; }
private:
  glm::vec3 position_{0.0f,0.0f,0.0f};
  float verticalVelocity_=0.0f;
  bool grounded_=true;
  bool jumpWasDown_=false;
};
}