#pragma once
#include <glm/glm.hpp>
#include "wf/input.hpp"
struct GLFWwindow;

namespace wf {
class Camera {
public:
  void update(GLFWwindow* window, float dt, const glm::vec3& followTarget);
  void updateOrbit(float deltaX,float deltaY,const glm::vec3& followTarget);
  void update(const InputState& input,const glm::vec3& followTarget);
  float yawRadians() const { return glm::radians(yaw_); }
  glm::mat4 view() const;
  glm::vec3 position() const { return position_; }
  glm::vec3 target() const { return target_; }
private:
  glm::vec3 target_{0.0f, 1.0f, 0.0f};
  glm::vec3 position_{0.0f, 4.0f, 9.0f};
  float yaw_ = -90.0f, pitch_ = -18.0f, distance_ = 8.0f;
  double lastX_ = 0.0, lastY_ = 0.0;
  bool mouseReady_ = false;
};
}