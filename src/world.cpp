#include "wf/world.hpp"
#include <algorithm>
#include <cmath>

namespace wf {
float World::terrainHeight(float x,float z) {
  const float broad=std::sin(x*0.018f)*std::cos(z*0.021f)*2.7f;
  const float ridge=std::sin((x+z)*0.047f)*1.05f;
  const float detail=std::sin(x*0.13f+std::cos(z*0.09f))*0.22f;
  return broad+ridge+detail;
}
void World::updateObjectives(const glm::vec3& player) {
  for(std::size_t i=0;i<shards_.size();++i) {
    if(shardTaken_[i]) continue;
    const glm::vec2 delta=glm::vec2(player.x,player.z)-shards_[i];
    if(glm::dot(delta,delta)<2.6f*2.6f) {
      shardTaken_[i]=true;
      ++collected_;
    }
  }
}
void World::tree(Renderer&r,float x,float z,float scale) const {
  const float y=terrainHeight(x,z);
  r.box({x,y+1.15f*scale,z},{0.34f*scale,2.3f*scale,0.34f*scale},{0.31f,0.19f,0.10f});
  r.pyramid({x,y+1.1f*scale,z},2.2f*scale,2.5f*scale,{0.12f,0.34f,0.19f});
  r.pyramid({x,y+2.0f*scale,z},1.65f*scale,2.1f*scale,{0.16f,0.43f,0.23f});
  r.pyramid({x,y+2.75f*scale,z},1.05f*scale,1.55f*scale,{0.19f,0.48f,0.25f});
}
void World::render(Renderer&r,const glm::vec3& player,float clock) const {
  constexpr float cell=1.5f;
  const int centerX=static_cast<int>(std::floor(player.x/cell));
  const int centerZ=static_cast<int>(std::floor(player.z/cell));
  constexpr int radius=44;
  for(int x=centerX-radius;x<centerX+radius;++x) for(int z=centerZ-radius;z<centerZ+radius;++z) {
    const float wx=x*cell,wz=z*cell;
    const glm::vec3 a(wx,terrainHeight(wx,wz),wz),b(wx+cell,terrainHeight(wx+cell,wz),wz);
    const glm::vec3 c(wx+cell,terrainHeight(wx+cell,wz+cell),wz+cell),d(wx,terrainHeight(wx,wz+cell),wz+cell);
    const float variation=0.94f+0.06f*std::sin(wx*0.37f+wz*0.21f);
    glm::vec3 grass=glm::vec3(0.22f,0.40f,0.20f)*variation;
    if(std::abs(wx-player.x)<12.0f&&std::abs(wz-player.z)<12.0f) grass=glm::vec3(0.29f,0.49f,0.25f)*variation;
    r.triangle(a,c,b,grass); r.triangle(a,d,c,grass*0.96f);
  }
  for(int x=centerX/8-9;x<=centerX/8+9;++x) for(int z=centerZ/8-9;z<=centerZ/8+9;++z) {
    const float seed=std::sin(x*127.1f+z*311.7f)*43758.5f;
    const float ox=(seed-std::floor(seed))*5.0f;
    const float oz=(std::sin(seed*0.71f)*0.5f+0.5f)*5.0f;
    const float tx=x*12.0f+ox,tz=z*12.0f+oz;
    if(glm::distance(glm::vec2(tx,tz),glm::vec2(player.x,player.z))>4.2f)
      tree(r,tx,tz,0.82f+0.28f*std::abs(std::sin(seed)));
    if(std::sin(seed*1.7f)>0.45f) {
      const float rx=tx+3.4f,rz=tz-2.6f,ry=terrainHeight(rx,rz);
      r.box({rx,ry+0.35f,rz},{1.1f,0.65f,0.9f},{0.34f,0.36f,0.32f});
      r.pyramid({rx,ry+0.66f,rz},0.82f,0.55f,{0.39f,0.40f,0.36f});
    }
  }
  for(std::size_t i=0;i<shards_.size();++i) if(!shardTaken_[i]) {
    const float sx=shards_[i].x,sz=shards_[i].y,sy=terrainHeight(sx,sz);
    const float bob=0.16f*std::sin(clock*2.4f+static_cast<float>(i));
    r.box({sx,sy+0.42f+bob,sz},{0.42f,0.12f,0.42f},{0.12f,0.25f,0.34f});
    r.pyramid({sx,sy+0.50f+bob,sz},0.72f,1.35f,{0.16f,0.78f,0.94f});
    r.pyramid({sx,sy+0.50f+bob,sz},0.42f,0.92f,{0.58f,0.94f,1.0f});
  }
  for(int i=-55;i<55;++i) {
    const float z=player.z+i*1.4f;
    const float x=std::sin(z*0.035f)*8.0f;
    const glm::vec3 a(x-1.9f,terrainHeight(x,z)+0.055f,z),b(x+1.9f,terrainHeight(x,z)+0.055f,z);
    const glm::vec3 c(x+1.9f,terrainHeight(x,z+1.4f)+0.055f,z+1.4f),d(x-1.9f,terrainHeight(x,z+1.4f)+0.055f,z+1.4f);
    const float ripple=0.025f*std::sin(clock*2.0f+z*0.4f);
    r.triangle(a+glm::vec3(0,ripple,0),c,b,{0.10f,0.43f,0.65f});
    r.triangle(a+glm::vec3(0,ripple,0),d,c,{0.08f,0.37f,0.59f});
  }
  const float py=player.y;
  r.box({player.x,py+0.98f,player.z},{0.62f,1.05f,0.38f},{0.48f,0.25f,0.14f});
  r.box({player.x,py+1.05f,player.z+0.24f},{0.48f,0.62f,0.22f},{0.22f,0.18f,0.14f});
  r.box({player.x,py+1.72f,player.z},{0.48f,0.48f,0.45f},{0.82f,0.66f,0.48f});
  r.box({player.x,py+1.99f,player.z},{0.52f,0.12f,0.50f},{0.16f,0.12f,0.10f});
  r.box({player.x-0.42f,py+1.08f,player.z},{0.22f,0.76f,0.24f},{0.64f,0.32f,0.19f});
  r.box({player.x+0.42f,py+1.08f,player.z},{0.22f,0.76f,0.24f},{0.64f,0.32f,0.19f});
  r.box({player.x-0.43f,py+0.64f,player.z},{0.20f,0.16f,0.22f},{0.79f,0.63f,0.46f});
  r.box({player.x+0.43f,py+0.64f,player.z},{0.20f,0.16f,0.22f},{0.79f,0.63f,0.46f});
  r.box({player.x-0.18f,py+0.28f,player.z},{0.22f,0.52f,0.24f},{0.13f,0.17f,0.21f});
  r.box({player.x+0.18f,py+0.28f,player.z},{0.22f,0.52f,0.24f},{0.13f,0.17f,0.21f});
  r.box({player.x-0.18f,py+0.08f,player.z+0.04f},{0.25f,0.16f,0.34f},{0.10f,0.10f,0.10f});
  r.box({player.x+0.18f,py+0.08f,player.z+0.04f},{0.25f,0.16f,0.34f},{0.10f,0.10f,0.10f});
}
}