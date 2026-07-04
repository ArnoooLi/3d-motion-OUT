#pragma once
#include "pch.h"

// Custom window message delivered when the tray icon is interacted with.
constexpr UINT kTrayCallbackMsg = WM_APP + 1;

class Tray {
 public:
  bool Create(HWND hwnd, HINSTANCE inst);
  void Remove();
  // Pop up the context menu at the cursor (call on right-click).
  void ShowContextMenu(HWND hwnd);

 private:
  NOTIFYICONDATAW nid_{};
};
