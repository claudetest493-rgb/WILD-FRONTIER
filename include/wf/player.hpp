#pragma once
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
namespace wf {
class Player {
public:
  void update(GLFWwindow* window,float dt,float cameraYaw);
  glm::vec3 position() const { return position_; }
private:
  glm::vec3 position_{0.0f,0.0f,0.0f};
  float verticalVelocity_=0.0f;
  bool grounded_=true;
  bool jumpWasDown_=false;
};
}