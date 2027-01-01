#pragma once

namespace wf {
// Platform-neutral controls shared by desktop keyboard/mouse and Android touch UI.
// Axes are normalized to [-1, 1]; look values are frame deltas in pixels.
struct InputState {
  float moveX=0.0f;
  float moveY=0.0f;
  float lookX=0.0f;
  float lookY=0.0f;
  bool sprint=false;
  bool jump=false;
};
}
