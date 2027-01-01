#include "wf/camera.hpp"
#include "wf/renderer.hpp"
#include "wf/world.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>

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
  wf::Camera camera; wf::World world;
  double previous=glfwGetTime(); float elapsed=0.0f;
  while(!glfwWindowShouldClose(window)) {
    const double now=glfwGetTime();
    const float dt=std::clamp(static_cast<float>(now-previous),0.0f,0.05f); previous=now; elapsed+=dt;
    glfwPollEvents();
    if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(window,1);
    camera.update(window,dt);
    int width,height; glfwGetFramebufferSize(window,&width,&height);
    if(width>0&&height>0) {
      glm::mat4 projection=glm::perspective(glm::radians(65.0f),static_cast<float>(width)/height,0.1f,450.0f);
      renderer.begin(width,height,projection*camera.view());
      world.render(renderer,camera.position(),elapsed);
      renderer.end();
    }
    glfwSwapBuffers(window);
  }
  glfwDestroyWindow(window); glfwTerminate(); return 0;
}