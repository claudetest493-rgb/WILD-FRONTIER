#include "wf/camera.hpp"
#include "wf/renderer.hpp"
#include "wf/world.hpp"
#include "wf/player.hpp"
#include "wf/network.hpp"
#include <cstdlib>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <glm/gtc/matrix_transform.hpp>

int main() {
  if(!glfwInit()) { std::cerr<<"GLFW initialization failed\n"; return 1; }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
  glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_SAMPLES,4);
  GLFWwindow* window=glfwCreateWindow(1280,720,"WILD FRONTIER",nullptr,nullptr);
  if(!window) { glfwTerminate(); return 1; }
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);
  if(!gladLoadGL(glfwGetProcAddress)) { std::cerr<<"OpenGL loader failed\n"; return 1; }
  wf::Renderer renderer;
  if(!renderer.initialize()) { std::cerr<<"Renderer initialization failed\n"; return 1; }
  wf::Camera camera; wf::World world; wf::Player player; wf::NetworkClient network;
  if(const char* host=std::getenv("WILDFRONTIER_SERVER")) { if(network.connectTo(host)) std::cout<<"Connecting to multiplayer server: "<<host<<"\\n"; }
  double previous=glfwGetTime(); double fpsWindow=previous; int fpsFrames=0; float elapsed=0.0f;
  while(!glfwWindowShouldClose(window)) {
    const double now=glfwGetTime();
    const float dt=std::clamp(static_cast<float>(now-previous),0.0f,0.05f); previous=now; elapsed+=dt;
    glfwPollEvents();
    if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(window,1);
    player.update(window,dt,camera.yawRadians());
    network.update(player.position(),dt);
    world.updateObjectives(player.position());
    camera.update(window,dt,player.position()+glm::vec3(0.0f,1.45f,0.0f));
    int width,height; glfwGetFramebufferSize(window,&width,&height);
    if(width>0&&height>0) {
      glm::mat4 projection=glm::perspective(glm::radians(65.0f),static_cast<float>(width)/height,0.1f,450.0f);
      renderer.begin(width,height,projection*camera.view(),elapsed);
      world.render(renderer,player.position(),elapsed);
      for(const auto& remote:network.remotePlayers()) {
        const auto p=remote.position;
        renderer.box({p.x,p.y+1.0f,p.z},{0.62f,1.05f,0.38f},{0.12f,0.35f,0.82f});
        renderer.box({p.x,p.y+1.72f,p.z},{0.48f,0.48f,0.45f},{0.82f,0.68f,0.52f});
      }
      renderer.end();
    }
    glfwSwapBuffers(window);
    ++fpsFrames;
    if(now-fpsWindow>=0.5) {
      const int fps=static_cast<int>(fpsFrames/(now-fpsWindow));
      const std::string objective=world.missionComplete()?"MISSION COMPLETE":"SHARDS "+std::to_string(world.collectedShards())+"/3";
      const std::string online=network.serverFull()?"SERVER FULL":(network.connected()?"ONLINE":"OFFLINE");
      const std::string title="WILD FRONTIER  |  "+online+"  |  "+objective+"  |  "+std::to_string(fps)+" FPS";
      glfwSetWindowTitle(window,title.c_str()); fpsFrames=0; fpsWindow=now;
    }
  }
  glfwDestroyWindow(window); glfwTerminate(); return 0;
}