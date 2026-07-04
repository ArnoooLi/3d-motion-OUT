#pragma once
#include "pch.h"
#include "types.h"
#include "overlay_window.h"
#include "hotkey.h"

class App {
 public:
  App() = default;
  ~App();

  bool Initialize(HINSTANCE hInstance, LPWSTR cmdLine, int showCmd);
  int  Run();
  void Quit();

  OverlayWindow& Window() { return window_; }

 private:
  void DrawFrame(ID2D1RenderTarget* rt);
  void OnHotkey(int id);
  void UpdateTimer();

  HINSTANCE instance_ = nullptr;
  OverlayWindow window_;
  HotkeyManager hotkeys_;
  OverlayParams overlay_;
  CrosshairParams crosshair_;
  ClockParams clock_;
  std::wstring configPath_;
  bool quitting_ = false;
};
