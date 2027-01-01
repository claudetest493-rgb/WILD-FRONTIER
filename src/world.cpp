#include "wf/world.hpp"
#include <algorithm>
#include <cmath>

namespace wf {
float World::terrainHeight(float x,float z) {
  const float broad=std::sin(x*0.018f)*std::cos(z*0.021f)*2.2f;
  const float ridge=std::sin((x+z)*0.047f)*0.8f;
  const float detail=std::sin(x*0.13f+std::cos(z*0.09f))*0.22f;
  return broad+ridge+detail;
}
void World::tree(Renderer&r,float x,float z,float scale) const {
  const float y=terrainHeight(x,z);
  r.box({x,y+1.15f*scale,z},{0.34f*scale,2.3f*scale,0.34f*scale},{0.31f,0.19f,0.10f});
  r.pyramid({x,y+1.1f*scale,z},2.2f*scale,2.5f*scale,{0.12f,0.34f,0.19f});
  r.pyramid({x,y+2.0f*scale,z},1.65f*scale,2.1f*scale,{0.16f,0.43f,0.23f});
}
void World::render(Renderer&r,const glm::vec3& player,float clock) const {
  const int centerX=static_cast<int>(std::floor(player.x/3.0f));
  const int centerZ=static_cast<int>(std::floor(player.z/3.0f));
  constexpr int radius=22;
  for(int x=centerX-radius;x<centerX+radius;++x) for(int z=centerZ-radius;z<centerZ+radius;++z) {
    const float wx=x*3.0f,wz=z*3.0f;
    const glm::vec3 a(wx,terrainHeight(wx,wz),wz),b(wx+3,terrainHeight(wx+3,wz),wz);
    const glm::vec3 c(wx+3,terrainHeight(wx+3,wz+3),wz+3),d(wx,terrainHeight(wx,wz+3),wz+3);
    const float variation=0.94f+0.06f*std::sin(wx*0.37f+wz*0.21f);
    glm::vec3 grass=glm::vec3(0.22f,0.40f,0.20f)*variation;
    if(std::abs(wx-player.x)<12.0f&&std::abs(wz-player.z)<12.0f) grass=glm::vec3(0.29f,0.49f,0.25f)*variation;
    r.triangle(a,c,b,grass); r.triangle(a,d,c,grass*0.96f);
  }
  for(int x=centerX-18;x<=centerX+18;x+=4) for(int z=centerZ-18;z<=centerZ+18;z+=4) {
    const float hash=std::sin(x*127.1f+z*311.7f)*43758.5f;
    const float offset=(hash-std::floor(hash))*1.6f;
    const float tx=x*3.0f+offset,tz=z*3.0f+0.4f;
    if(glm::distance(glm::vec2(tx,tz),glm::vec2(player.x,player.z))>4.0f)
      tree(r,tx,tz,0.8f+0.35f*std::abs(std::sin(hash)));
  }
  // River ribbon follows the valley and stays centered on the moving terrain window.
  for(int i=-55;i<55;++i) {
    const float z=player.z+i*1.4f;
    const float x=std::sin(z*0.035f)*8.0f;
    const glm::vec3 a(x-1.9f,terrainHeight(x,z)+0.055f,z),b(x+1.9f,terrainHeight(x,z)+0.055f,z);
    const glm::vec3 c(x+1.9f,terrainHeight(x,z+1.4f)+0.055f,z+1.4f),d(x-1.9f,terrainHeight(x,z+1.4f)+0.055f,z+1.4f);
    const float ripple=0.025f*std::sin(clock*2.0f+z*0.4f);
    r.triangle(a+glm::vec3(0,ripple,0),c,b,{0.10f,0.43f,0.65f});
    r.triangle(a+glm::vec3(0,ripple,0),d,c,{0.08f,0.37f,0.59f});
  }
  // Explorer silhouette.
  const float py=player.y;
  r.box({player.x,py+0.92f,player.z},{0.62f,1.05f,0.38f},{0.78f,0.39f,0.19f});
  r.box({player.x,py+1.72f,player.z},{0.48f,0.48f,0.45f},{0.82f,0.66f,0.48f});
  r.box({player.x,py+1.99f,player.z},{0.52f,0.12f,0.50f},{0.18f,0.14f,0.12f});
  r.box({player.x-0.2f,py+0.25f,player.z},{0.2f,0.5f,0.22f},{0.16f,0.19f,0.25f});
  r.box({player.x+0.2f,py+0.25f,player.z},{0.2f,0.5f,0.22f},{0.16f,0.19f,0.25f});
}
}