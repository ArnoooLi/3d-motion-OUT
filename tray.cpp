#include "pch.h"
#include "tray.h"
#include "hotkey.h"
#include "resource.h"  // IDI_APP

bool Tray::Create(HWND hwnd, HINSTANCE inst) {
  nid_ = {};
  nid_.cbSize = sizeof(nid_);
  nid_.hWnd = hwnd;
  nid_.uID = 1;
  nid_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  nid_.uCallbackMessage = kTrayCallbackMsg;
  // Load the app icon from resources.
  HICON hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
  if (!hIcon) hIcon = LoadIconW(nullptr, IDI_APPLICATION);
  nid_.hIcon = hIcon;
  wcscpy_s(nid_.szTip, L"3D晕动症缓解叠加层");
  return Shell_NotifyIconW(NIM_ADD, &nid_) != 0;
}

void Tray::Remove() {
  Shell_NotifyIconW(NIM_DELETE, &nid_);
}

void Tray::ShowContextMenu(HWND hwnd) {
  HMENU menu = CreatePopupMenu();
  AppendMenuW(menu, MF_STRING, HK_TOGGLE_OVERLAY,   L"切换叠加层\tCtrl+Alt+O");
  AppendMenuW(menu, MF_STRING, HK_TOGGLE_CROSSHAIR, L"切换准星\tCtrl+Alt+C");
  AppendMenuW(menu, MF_STRING, HK_TOGGLE_CLOCK,     L"切换时钟\tCtrl+Alt+T");
  AppendMenuW(menu, MF_STRING, HK_CYCLE_SPLIT,      L"切换分屏\tCtrl+Alt+S");
  AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(menu, MF_STRING, HK_COLOR_RED,    L"颜色：红色\tCtrl+Alt+R");
  AppendMenuW(menu, MF_STRING, HK_COLOR_GREEN,  L"颜色：绿色\tCtrl+Alt+G");
  AppendMenuW(menu, MF_STRING, HK_COLOR_YELLOW, L"颜色：黄色\tCtrl+Alt+Y");
  AppendMenuW(menu, MF_STRING, HK_COLOR_CUSTOM, L"颜色：自定义\tCtrl+Alt+X");
  AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(menu, MF_STRING, HK_SETTINGS, L"设置...");
  AppendMenuW(menu, MF_STRING, HK_QUIT,     L"退出\tCtrl+Alt+Q");

  POINT pt;
  GetCursorPos(&pt);
  // SetForegroundWindow is required so the menu dismisses on click-away.
  SetForegroundWindow(hwnd);
  TrackPopupMenu(menu, TPM_RIGHTALIGN | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd,
                 nullptr);
  DestroyMenu(menu);
}
