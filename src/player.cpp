#include "wf/player.hpp"
#include "wf/world.hpp"
#include <glm/gtc/constants.hpp>
#include <cmath>
namespace wf {
void Player::update(GLFWwindow* window,float dt,float cameraYaw) {
  glm::vec3 forward(std::cos(cameraYaw),0.0f,std::sin(cameraYaw));
  glm::vec3 right(-forward.z,0.0f,forward.x);
  glm::vec3 direction(0.0f);
  if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS) direction+=forward;
  if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS) direction-=forward;
  if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS) direction+=right;
  if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS) direction-=right;
  if(glm::length(direction)>0.001f) {
    direction=glm::normalize(direction);
    const float speed=glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS?8.0f:4.5f;
    position_+=direction*speed*dt;
  }
  const bool jumpDown=glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS;
  if(grounded_&&jumpDown&&!jumpWasDown_) { verticalVelocity_=7.0f; grounded_=false; }
  jumpWasDown_=jumpDown;
  verticalVelocity_-=19.0f*dt;
  position_.y+=verticalVelocity_*dt;
  const float floor=World::terrainHeight(position_.x,position_.z);
  if(position_.y<=floor) { position_.y=floor; verticalVelocity_=0.0f; grounded_=true; }
}
}