#include "wf/camera.hpp"
#include "wf/input.hpp"
#include "wf/player.hpp"
#include "wf/renderer.hpp"
#include "wf/world.hpp"
#include <android/input.h>
#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <memory>

namespace {
constexpr char LOG_TAG[]="WildFrontier";
enum TouchRole { TOUCH_NONE, TOUCH_MOVE, TOUCH_LOOK, TOUCH_JUMP };
struct Game {
  android_app* app=nullptr;
  EGLDisplay display=EGL_NO_DISPLAY;
  EGLSurface surface=EGL_NO_SURFACE;
  EGLContext context=EGL_NO_CONTEXT;
  int width=0,height=0;
  wf::Renderer renderer;
  wf::Camera camera;
  wf::World world;
  wf::Player player;
  wf::InputState input;
  std::array<int,10> roles{};
  std::array<float,10> anchorX{},anchorY{},lastX{},lastY{};
  bool ready=false;
  bool running=false;
  float elapsed=0.0f;
};
bool createEgl(Game& g) {
  g.display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if(g.display==EGL_NO_DISPLAY || !eglInitialize(g.display,nullptr,nullptr)) return false;
  const EGLint attrs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,
    EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,16,EGL_NONE};
  EGLConfig config{}; EGLint count=0;
  if(!eglChooseConfig(g.display,attrs,&config,1,&count)||count==0) return false;
  EGLint format=0; eglGetConfigAttrib(g.display,config,EGL_NATIVE_VISUAL_ID,&format);
  ANativeWindow_setBuffersGeometry(g.app->window,0,0,format);
  g.surface=eglCreateWindowSurface(g.display,config,g.app->window,nullptr);
  const EGLint contextAttrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
  g.context=eglCreateContext(g.display,config,EGL_NO_CONTEXT,contextAttrs);
  if(g.surface==EGL_NO_SURFACE||g.context==EGL_NO_CONTEXT) return false;
  if(!eglMakeCurrent(g.display,g.surface,g.surface,g.context)) return false;
  eglQuerySurface(g.display,g.surface,EGL_WIDTH,&g.width);
  eglQuerySurface(g.display,g.surface,EGL_HEIGHT,&g.height);
  g.ready=g.renderer.initialize();
  g.running=g.ready;
  __android_log_print(ANDROID_LOG_INFO,LOG_TAG,"OpenGL ES 3 renderer %s",g.ready?"ready":"failed");
  return g.ready;
}
void destroyEgl(Game& g) {
  g.ready=false; g.running=false;
  if(g.display!=EGL_NO_DISPLAY) {
    eglMakeCurrent(g.display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    if(g.context!=EGL_NO_CONTEXT) eglDestroyContext(g.display,g.context);
    if(g.surface!=EGL_NO_SURFACE) eglDestroySurface(g.display,g.surface);
    eglTerminate(g.display);
  }
  g.display=EGL_NO_DISPLAY; g.surface=EGL_NO_SURFACE; g.context=EGL_NO_CONTEXT;
}
void command(android_app* app,int32_t cmd) {
  auto& g=*static_cast<Game*>(app->userData);
  if(cmd==APP_CMD_INIT_WINDOW && app->window) createEgl(g);
  else if(cmd==APP_CMD_TERM_WINDOW) destroyEgl(g);
}
int input(android_app* app,AInputEvent* event) {
  auto& g=*static_cast<Game*>(app->userData);
  if(AInputEvent_getType(event)!=AINPUT_EVENT_TYPE_MOTION) return 0;
  const int action=AMotionEvent_getAction(event);
  const int masked=action&AMOTION_EVENT_ACTION_MASK;
  const int index=(action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
  const int count=AMotionEvent_getPointerCount(event);
  auto assign=[&](int i) {
    const float x=AMotionEvent_getX(event,i),y=AMotionEvent_getY(event,i);
    g.anchorX[i]=g.lastX[i]=x; g.anchorY[i]=g.lastY[i]=y;
    if(x<g.width*0.46f) g.roles[i]=TOUCH_MOVE;
    else if(x>g.width*0.78f && y>g.height*0.70f) g.roles[i]=TOUCH_JUMP;
    else g.roles[i]=TOUCH_LOOK;
  };
  if(masked==AMOTION_EVENT_ACTION_DOWN||masked==AMOTION_EVENT_ACTION_POINTER_DOWN) {
    if(index<10) assign(index);
  } else if(masked==AMOTION_EVENT_ACTION_UP||masked==AMOTION_EVENT_ACTION_POINTER_UP) {
    if(index<10) g.roles[index]=TOUCH_NONE;
  } else if(masked==AMOTION_EVENT_ACTION_CANCEL) {
    g.roles.fill(TOUCH_NONE); g.input.moveX=0; g.input.moveY=0; g.input.jump=false;
  }
  if(masked==AMOTION_EVENT_ACTION_MOVE) {
    g.input.moveX=0; g.input.moveY=0; g.input.jump=false;
    for(int i=0;i<count&&i<10;++i) {
      const float x=AMotionEvent_getX(event,i),y=AMotionEvent_getY(event,i);
      if(g.roles[i]==TOUCH_MOVE) {
        g.input.moveX=std::clamp((x-g.anchorX[i])/105.0f,-1.0f,1.0f);
        g.input.moveY=std::clamp((g.anchorY[i]-y)/105.0f,-1.0f,1.0f);
        g.input.sprint=(g.input.moveX*g.input.moveX+g.input.moveY*g.input.moveY)>0.72f;
      } else if(g.roles[i]==TOUCH_LOOK) {
        g.input.lookX+=(x-g.lastX[i]); g.input.lookY+=(y-g.lastY[i]);
      } else if(g.roles[i]==TOUCH_JUMP) g.input.jump=true;
      g.lastX[i]=x; g.lastY[i]=y;
    }
  }
  if(masked==AMOTION_EVENT_ACTION_UP||masked==AMOTION_EVENT_ACTION_CANCEL) {
    g.input.moveX=0; g.input.moveY=0; g.input.sprint=false; g.input.jump=false;
  }
  return 1;
}
void draw(Game& g,float dt) {
  if(!g.ready||g.width<=0||g.height<=0) return;
  g.elapsed+=dt;
  g.player.update(g.input,dt,g.camera.yawRadians());
  g.world.updateObjectives(g.player.position());
  g.camera.update(g.input,g.player.position()+glm::vec3(0.0f,1.45f,0.0f));
  g.input.lookX=0; g.input.lookY=0;
  const glm::mat4 projection=glm::perspective(glm::radians(65.0f),
    static_cast<float>(g.width)/static_cast<float>(g.height),0.1f,450.0f);
  glViewport(0,0,g.width,g.height);
  g.renderer.begin(g.width,g.height,projection*g.camera.view(),g.elapsed);
  g.world.render(g.renderer,g.player.position(),g.elapsed);
  g.renderer.end();
  g.renderer.beginOverlay();
  g.renderer.box({-0.72f,-0.68f,0.0f},{0.34f,0.34f,0.025f},{0.12f,0.20f,0.24f});
  g.renderer.box({-0.72f+g.input.moveX*0.12f,-0.68f+g.input.moveY*0.12f,0.025f},
    {0.13f,0.13f,0.025f},{0.45f,0.62f,0.68f});
  g.renderer.box({0.80f,-0.70f,0.0f},{0.20f,0.20f,0.025f},
    {g.input.jump?0.25f:0.35f,0.55f,0.72f});
  g.renderer.endOverlay();
  eglSwapBuffers(g.display,g.surface);
}
}
void android_main(android_app* app) {
  app_dummy();
  Game game; game.app=app;
  app->userData=&game; app->onAppCmd=command; app->onInputEvent=input;
  auto previous=std::chrono::steady_clock::now();
  while(!app->destroyRequested) {
    int events=0; android_poll_source* source=nullptr;
    while(ALooper_pollOnce(game.ready?0:100,-1,&events,reinterpret_cast<void**>(&source))>=0) {
      if(source) source->process(app,source);
      if(app->destroyRequested) break;
    }
    if(game.ready&&game.running) {
      const auto now=std::chrono::steady_clock::now();
      const float dt=std::clamp(std::chrono::duration<float>(now-previous).count(),0.0f,0.05f);
      previous=now; draw(game,dt);
    } else previous=std::chrono::steady_clock::now();
  }
  destroyEgl(game);
}
