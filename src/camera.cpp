#include "wf/camera.hpp"
#ifndef __ANDROID__
#include <GLFW/glfw3.h>
#endif
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace wf {
#ifndef __ANDROID__
void Camera::update(GLFWwindow* window, float dt, const glm::vec3& followTarget) {
  (void)dt;
  double x, y; glfwGetCursorPos(window, &x, &y);
  if (!mouseReady_) { lastX_=x; lastY_=y; mouseReady_=true; }
  float dx=0.0f,dy=0.0f;
  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS) {
    dx=static_cast<float>(x-lastX_);
    dy=static_cast<float>(y-lastY_);
  }
  lastX_=x; lastY_=y;
  updateOrbit(dx,dy,followTarget);
}
#endif
void Camera::update(const InputState& input,const glm::vec3& followTarget) {
  updateOrbit(input.lookX,input.lookY,followTarget);
}
void Camera::updateOrbit(float deltaX,float deltaY,const glm::vec3& followTarget) {
  yaw_ += deltaX*0.16f;
  pitch_ -= deltaY*0.13f;
  pitch_=std::clamp(pitch_,-55.0f,8.0f);
  target_=followTarget;
  const float p=glm::radians(pitch_);
  const float yaw=glm::radians(yaw_);
  glm::vec3 offset(-std::cos(p)*std::cos(yaw),-std::sin(p),-std::cos(p)*std::sin(yaw));
  position_=target_+offset*distance_;

}
glm::mat4 Camera::view() const { return glm::lookAt(position_,target_,glm::vec3(0,1,0)); }
}