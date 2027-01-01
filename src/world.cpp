#include "wf/world.hpp"
#include <cmath>

namespace wf {
float World::terrainHeight(float x,float z) {
  return 0.35f*std::sin(x*0.075f)*std::cos(z*0.061f)+0.18f*std::sin((x+z)*0.12f);
}
void World::tree(Renderer&r,float x,float z,float scale) const {
  float y=terrainHeight(x,z);
  r.box({x,y+1.15f*scale,z},{0.34f*scale,2.3f*scale,0.34f*scale},{0.31f,0.19f,0.10f});
  r.pyramid({x,y+1.1f*scale,z},2.2f*scale,2.5f*scale,{0.12f,0.34f,0.19f});
  r.pyramid({x,y+2.0f*scale,z},1.65f*scale,2.1f*scale,{0.16f,0.43f,0.23f});
}
void World::render(Renderer&r,const glm::vec3& player,float clock) const {
  (void)clock;
  const int radius=22;
  for(int x=-radius;x<radius;++x) for(int z=-radius;z<radius;++z) {
    float wx=x*3.0f,wz=z*3.0f;
    glm::vec3 a(wx,terrainHeight(wx,wz),wz),b(wx+3,terrainHeight(wx+3,wz),wz);
    glm::vec3 c(wx+3,terrainHeight(wx+3,wz+3),wz+3),d(wx,terrainHeight(wx,wz+3),wz+3);
    float variation=0.92f+0.08f*std::sin(wx*0.37f+wz*0.21f);
    glm::vec3 grass=(std::abs(wx)<12&&std::abs(wz)<12)?glm::vec3(0.28f,0.48f,0.25f):glm::vec3(0.22f,0.39f,0.20f);
    grass*=variation;
    r.triangle(a,c,b,grass); r.triangle(a,d,c,grass*0.96f);
  }
  for(int x=-18;x<=18;x+=4) for(int z=-18;z<=18;z+=4) {
    float hash=std::sin(x*127.1f+z*311.7f)*43758.5f; float offset=(hash-std::floor(hash))*1.6f;
    float tx=x*3.0f+offset,tz=z*3.0f+0.4f;
    if(glm::distance(glm::vec2(tx,tz),glm::vec2(player.x,player.z))>4.0f) tree(r,tx,tz,0.8f+0.35f*std::abs(std::sin(hash)));
  }
  // A winding river ribbon through the valley.
  for(int i=-55;i<55;++i) {
    float z=i*1.4f, x=std::sin(z*0.035f)*8.0f;
    glm::vec3 a(x-1.9f,terrainHeight(x,z)+0.035f,z),b(x+1.9f,terrainHeight(x,z)+0.035f,z);
    glm::vec3 c(x+1.9f,terrainHeight(x,z+1.4f)+0.035f,z+1.4f),d(x-1.9f,terrainHeight(x,z+1.4f)+0.035f,z+1.4f);
    r.triangle(a,c,b,{0.12f,0.48f,0.68f}); r.triangle(a,d,c,{0.10f,0.42f,0.62f});
  }
  // Player avatar: simple readable low-poly explorer silhouette.
  float py=terrainHeight(player.x,player.z);
  r.box({player.x,py+0.92f,player.z},{0.62f,1.05f,0.38f},{0.78f,0.39f,0.19f});
  r.box({player.x,py+1.72f,player.z},{0.48f,0.48f,0.45f},{0.82f,0.66f,0.48f});
  r.box({player.x,py+1.99f,player.z},{0.52f,0.12f,0.50f},{0.18f,0.14f,0.12f});
  r.box({player.x-0.2f,py+0.25f,player.z},{0.2f,0.5f,0.22f},{0.16f,0.19f,0.25f});
  r.box({player.x+0.2f,py+0.25f,player.z},{0.2f,0.5f,0.22f},{0.16f,0.19f,0.25f});
}
}