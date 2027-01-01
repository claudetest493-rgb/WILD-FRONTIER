#include "wf/renderer.hpp"
#include <iostream>
#include <cstddef>

namespace wf {
#ifdef __ANDROID__
#define WF_SHADER_VERSION "#version 300 es\nprecision highp float;\n"
#else
#define WF_SHADER_VERSION "#version 330 core\n"
#endif
static GLuint compile(GLenum type,const char* source) {
  GLuint shader=glCreateShader(type); glShaderSource(shader,1,&source,nullptr); glCompileShader(shader);
  GLint ok=0; glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
  if(!ok){ char log[2048]{}; glGetShaderInfoLog(shader,sizeof(log),nullptr,log); std::cerr<<log<<"\n"; glDeleteShader(shader); return 0; }
  return shader;
}
bool Renderer::initialize() {
  const char* vs=WF_SHADER_VERSION R"(
  layout(location=0) in vec3 aPosition; layout(location=1) in vec3 aColor;
  uniform mat4 uVP; out vec3 color; out vec3 worldPos;
  void main(){ worldPos=aPosition; color=aColor; gl_Position=uVP*vec4(aPosition,1.0); })";
  const char* fs=WF_SHADER_VERSION R"(
  in vec3 color; in vec3 worldPos; out vec4 FragColor;
  uniform float uTime;
  void main(){
    float daylight=0.25+0.75*(0.5+0.5*sin(uTime*0.025-1.5708));
    vec3 lightDir=normalize(vec3(-0.45,0.35+0.75*daylight,-0.3));
    float diffuse=max(dot(normalize(cross(dFdx(worldPos),dFdy(worldPos))),lightDir),0.0);
    float lighting=0.30+daylight*0.35+diffuse*(0.20+0.45*daylight);
    vec3 lit=color*lighting;
    float fog=clamp((length(worldPos)-35.0)/180.0,0.0,0.72);
    vec3 sky=mix(vec3(0.035,0.055,0.11),vec3(0.48,0.68,0.82),daylight);
    FragColor=vec4(mix(lit,sky,fog),1.0);
  })";
  GLuint v=compile(GL_VERTEX_SHADER,vs), f=compile(GL_FRAGMENT_SHADER,fs);
  if(!v||!f) return false;
  program_=glCreateProgram(); glAttachShader(program_,v); glAttachShader(program_,f); glLinkProgram(program_);
  glDeleteShader(v); glDeleteShader(f);
  GLint ok=0; glGetProgramiv(program_,GL_LINK_STATUS,&ok); if(!ok) return false;
  vpLocation_=glGetUniformLocation(program_,"uVP");
  timeLocation_=glGetUniformLocation(program_,"uTime");
  glGenVertexArrays(1,&vao_); glGenBuffers(1,&vbo_); glBindVertexArray(vao_); glBindBuffer(GL_ARRAY_BUFFER,vbo_);
  glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,position));
  glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,color));
  glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
#ifndef __ANDROID__
  glEnable(GL_MULTISAMPLE);
#endif
  return true;
}
void Renderer::begin(int width,int height,const glm::mat4& viewProjection,float timeOfDay) {
  glViewport(0,0,width,height); glClearColor(0.48f,0.68f,0.82f,1.0f); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  vp_=viewProjection; vertices_.clear(); glUseProgram(program_); glUniformMatrix4fv(vpLocation_,1,GL_FALSE,&vp_[0][0]); glUniform1f(timeLocation_,timeOfDay);
}
void Renderer::triangle(const glm::vec3&a,const glm::vec3&b,const glm::vec3&c,const glm::vec3&color) {
  vertices_.push_back({a,color}); vertices_.push_back({b,color}); vertices_.push_back({c,color});
}
void Renderer::face(const glm::vec3&a,const glm::vec3&b,const glm::vec3&c,const glm::vec3&d,const glm::vec3&color) {
  triangle(a,b,c,color); triangle(a,c,d,color);
}
void Renderer::box(const glm::vec3& p,const glm::vec3& s,const glm::vec3& c) {
  glm::vec3 h=s*0.5f;
  glm::vec3 a=p+glm::vec3(-h.x,-h.y,-h.z),b=p+glm::vec3(h.x,-h.y,-h.z),cc=p+glm::vec3(h.x,h.y,-h.z),d=p+glm::vec3(-h.x,h.y,-h.z);
  glm::vec3 e=p+glm::vec3(-h.x,-h.y,h.z),f=p+glm::vec3(h.x,-h.y,h.z),g=p+glm::vec3(h.x,h.y,h.z),hh=p+glm::vec3(-h.x,h.y,h.z);
  face(a,d,cc,b,c); face(e,f,g,hh,c*0.92f); face(a,e,hh,d,c*1.06f); face(b,cc,g,f,c*0.82f); face(d,hh,g,cc,c*1.12f); face(a,b,f,e,c*0.88f);
}
void Renderer::pyramid(const glm::vec3& base,float width,float height,const glm::vec3& color) {
  float h=width*0.5f; glm::vec3 a=base+glm::vec3(-h,0,-h),b=base+glm::vec3(h,0,-h),c=base+glm::vec3(h,0,h),d=base+glm::vec3(-h,0,h),tip=base+glm::vec3(0,height,0);
  face(a,d,c,b,color*0.75f); triangle(a,b,tip,color); triangle(b,c,tip,color*0.9f); triangle(c,d,tip,color*0.78f); triangle(d,a,tip,color*0.92f);
}
void Renderer::end() {
  if(!vertices_.empty()) { glBindVertexArray(vao_); glBindBuffer(GL_ARRAY_BUFFER,vbo_); glBufferData(GL_ARRAY_BUFFER,vertices_.size()*sizeof(Vertex),vertices_.data(),GL_STREAM_DRAW); glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(vertices_.size())); }
}
void Renderer::beginOverlay() {
  vertices_.clear();
  vp_=glm::mat4(1.0f);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glUseProgram(program_);
  glUniformMatrix4fv(vpLocation_,1,GL_FALSE,&vp_[0][0]);
  glUniform1f(timeLocation_,0.0f);
}
void Renderer::endOverlay() {
  end();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
}
Renderer::~Renderer(){ if(vbo_)glDeleteBuffers(1,&vbo_); if(vao_)glDeleteVertexArrays(1,&vao_); if(program_)glDeleteProgram(program_); }
}