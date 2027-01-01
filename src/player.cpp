#include "wf/player.hpp"
#include "wf/world.hpp"
#ifndef __ANDROID__
#include <GLFW/glfw3.h>
#endif
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
namespace wf {
#ifndef __ANDROID__
void Player::update(GLFWwindow* window,float dt,float cameraYaw) {
  InputState input;
  input.moveY=(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS?1.0f:0.0f)-(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS?1.0f:0.0f);
  input.moveX=(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS?1.0f:0.0f)-(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS?1.0f:0.0f);
  input.sprint=glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS;
  input.jump=glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS;
  update(input,dt,cameraYaw);
}
#endif
void Player::update(const InputState& input,float dt,float cameraYaw) {
  dt=std::clamp(dt,0.0f,0.05f);
  glm::vec3 forward(std::cos(cameraYaw),0.0f,std::sin(cameraYaw));
  glm::vec3 right(-forward.z,0.0f,forward.x);
  glm::vec3 direction=forward*std::clamp(input.moveY,-1.0f,1.0f)+right*std::clamp(input.moveX,-1.0f,1.0f);
  if(glm::length(direction)>0.001f) {
    direction=glm::normalize(direction);
    const float speed=input.sprint?8.0f:4.5f;
    position_+=direction*speed*dt;
  }
  const bool jumpDown=input.jump;
  if(grounded_&&jumpDown&&!jumpWasDown_) { verticalVelocity_=7.0f; grounded_=false; }
  jumpWasDown_=jumpDown;
  verticalVelocity_-=19.0f*dt;
  position_.y+=verticalVelocity_*dt;
  const float floor=World::terrainHeight(position_.x,position_.z);
  if(position_.y<=floor) { position_.y=floor; verticalVelocity_=0.0f; grounded_=true; }
}
}