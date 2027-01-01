#include "wf/camera.hpp"
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace wf {
void Camera::update(GLFWwindow* window, float dt, const glm::vec3& followTarget) {
  (void)dt;
  double x, y; glfwGetCursorPos(window, &x, &y);
  if (!mouseReady_) { lastX_=x; lastY_=y; mouseReady_=true; }
  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS) {
    yaw_ += static_cast<float>(x-lastX_)*0.16f;
    pitch_ -= static_cast<float>(y-lastY_)*0.13f;
    pitch_=std::clamp(pitch_,-55.0f,8.0f);
  }
  lastX_=x; lastY_=y;
  target_=followTarget;
  const float p=glm::radians(pitch_);
  const float yaw=glm::radians(yaw_);
  glm::vec3 offset(std::cos(p)*std::cos(yaw),-std::sin(p),std::cos(p)*std::sin(yaw));
  position_=target_-offset*distance_+glm::vec3(0,1.6f,0);

}
glm::mat4 Camera::view() const { return glm::lookAt(position_,target_,glm::vec3(0,1,0)); }
}