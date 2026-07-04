#pragma once
#include "pch.h"

enum HotkeyId {
  HK_NONE = 0,
  HK_TOGGLE_OVERLAY = 1,
  HK_TOGGLE_CROSSHAIR,
  HK_TOGGLE_CLOCK,
  HK_CYCLE_SPLIT,
  HK_COLOR_RED,
  HK_COLOR_GREEN,
  HK_COLOR_YELLOW,
  HK_COLOR_CUSTOM,
  HK_QUIT,
  HK_SETTINGS = 100,  // tray-menu only (not a registered hotkey)
};

class HotkeyManager {
 public:
  // Register all default hotkeys against the given window.
  bool RegisterAll(HWND hwnd);
  // Unregister everything.
  void UnregisterAll();
  bool IsRegistered() const { return registered_; }

 private:
  HWND hwnd_ = nullptr;
  bool registered_ = false;
};
