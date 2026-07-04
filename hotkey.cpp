#include "pch.h"
#include "hotkey.h"

bool HotkeyManager::RegisterAll(HWND hwnd) {
  hwnd_ = hwnd;
  // Default bindings: Ctrl+Alt+<key>. Stored as {id, modifiers, vk}.
  struct { int id; UINT mod; UINT vk; } keys[] = {
    { HK_TOGGLE_OVERLAY,   MOD_CONTROL | MOD_ALT, 'O' },
    { HK_TOGGLE_CROSSHAIR, MOD_CONTROL | MOD_ALT, 'C' },
    { HK_TOGGLE_CLOCK,     MOD_CONTROL | MOD_ALT, 'T' },
    { HK_CYCLE_SPLIT,      MOD_CONTROL | MOD_ALT, 'S' },
    { HK_COLOR_RED,        MOD_CONTROL | MOD_ALT, 'R' },
    { HK_COLOR_GREEN,      MOD_CONTROL | MOD_ALT, 'G' },
    { HK_COLOR_YELLOW,     MOD_CONTROL | MOD_ALT, 'Y' },
    { HK_COLOR_CUSTOM,     MOD_CONTROL | MOD_ALT, 'X' },
    { HK_QUIT,             MOD_CONTROL | MOD_ALT, 'Q' },
  };
  bool allOk = true;
  for (const auto& k : keys) {
    if (!RegisterHotKey(hwnd, k.id, k.mod, k.vk)) {
      allOk = false;  // some other app may already own this hotkey
    }
  }
  registered_ = allOk;
  return allOk;
}

void HotkeyManager::UnregisterAll() {
  if (!hwnd_) return;
  for (int id = HK_TOGGLE_OVERLAY; id <= HK_QUIT; ++id) {
    UnregisterHotKey(hwnd_, id);
  }
  registered_ = false;
  hwnd_ = nullptr;
}
