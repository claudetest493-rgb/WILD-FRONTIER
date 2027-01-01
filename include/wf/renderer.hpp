#pragma once
#ifdef __ANDROID__
#include <GLES3/gl3.h>
#else
#include <glad/gl.h>
#endif
#include <glm/glm.hpp>
#include <vector>
#include <string>

namespace wf {
struct Vertex { glm::vec3 position; glm::vec3 color; };
class Renderer {
public:
  bool initialize();
  void begin(int width, int height, const glm::mat4& view, float timeOfDay);
  void triangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& color);
  void box(const glm::vec3& center, const glm::vec3& size, const glm::vec3& color);
  void pyramid(const glm::vec3& base, float width, float height, const glm::vec3& color);
  void end();
  void beginOverlay();
  void endOverlay();
  ~Renderer();
private:
  GLuint program_ = 0, vao_ = 0, vbo_ = 0;
  GLint vpLocation_ = -1, timeLocation_ = -1;
  glm::mat4 vp_{1.0f};
  std::vector<Vertex> vertices_;
  void face(const glm::vec3& a,const glm::vec3& b,const glm::vec3& c,const glm::vec3& d,const glm::vec3& color);
};
}