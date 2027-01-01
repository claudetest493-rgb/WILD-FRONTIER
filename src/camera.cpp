#include "wf/camera.hpp"
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace wf {
void Camera::update(GLFWwindow* window, float dt) {
  double x, y; glfwGetCursorPos(window, &x, &y);
  if (!mouseReady_) { lastX_=x; lastY_=y; mouseReady_=true; }
  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS) {
    yaw_ += static_cast<float>(x-lastX_)*0.16f;
    pitch_ -= static_cast<float>(y-lastY_)*0.13f;
    pitch_=std::clamp(pitch_,-55.0f,8.0f);
  }
  lastX_=x; lastY_=y;
  const float yaw=glm::radians(yaw_);
  glm::vec3 forward(std::cos(yaw),0.0f,std::sin(yaw));
  glm::vec3 right(-forward.z,0.0f,forward.x);
  glm::vec3 move(0.0f);
  if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS) move+=forward;
  if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS) move-=forward;
  if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS) move+=right;
  if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS) move-=right;
  if(glm::length(move)>0.01f) target_ += glm::normalize(move)*(glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS?7.0f:4.0f)*dt;
  const float p=glm::radians(pitch_);
  glm::vec3 offset(std::cos(p)*std::cos(yaw),-std::sin(p),std::cos(p)*std::sin(yaw));
  position_=target_-offset*distance_+glm::vec3(0,1.6f,0);
  target_.y=1.0f;
}
glm::mat4 Camera::view() const { return glm::lookAt(position_,target_,glm::vec3(0,1,0)); }
}