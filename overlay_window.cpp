#include "pch.h"
#include "overlay_window.h"
#include "hotkey.h"  // HotkeyId (menu item ids)
#include "resource.h"  // IDI_APP

namespace {
constexpr const wchar_t* kClassName = L"MotionSicknessOverlayWindow";
}

OverlayWindow::~OverlayWindow() {
  tray_.Remove();
  if (hwnd_) DestroyWindow(hwnd_);
}

bool OverlayWindow::Create(HINSTANCE hInstance) {
  instance_ = hInstance;

  WNDCLASSEXW wc = {};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = &OverlayWindow::WndProcThunk;
  wc.hInstance = hInstance;
  wc.lpszClassName = kClassName;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP));
  wc.hIconSm = wc.hIcon;
  RegisterClassExW(&wc);

  // Span the entire virtual desktop (all monitors).
  const int x = GetSystemMetrics(SM_XVIRTUALSCREEN);
  const int y = GetSystemMetrics(SM_YVIRTUALSCREEN);
  const int w = GetSystemMetrics(SM_CXVIRTUALSCREEN);
  const int h = GetSystemMetrics(SM_CYVIRTUALSCREEN);

  // Layered + transparent + topmost + noactivate + toolwindow.
  const DWORD exStyle = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST
                        | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW;
  const DWORD style = WS_POPUP;

  hwnd_ = CreateWindowExW(exStyle, kClassName, L"Motion Sickness Overlay",
                          style, x, y, w, h, nullptr, nullptr, hInstance, this);
  if (!hwnd_) return false;

  if (!renderer_.Initialize()) return false;
  if (!renderer_.Resize(hwnd_, w, h)) return false;
  tray_.Create(hwnd_, hInstance);
  return true;
}

void OverlayWindow::Show(bool show) {
  if (!hwnd_) return;
  visible_ = show;
  ShowWindow(hwnd_, show ? SW_SHOWNOACTIVATE : SW_HIDE);
}

void OverlayWindow::RequestRepaint() {
  if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
}

void OverlayWindow::RenderFrame() {
  if (!renderer_.Target()) return;
  if (renderer_.BeginDraw()) {
    if (paintCb_) paintCb_(renderer_.Target());
    renderer_.EndDraw();
  }
}

LRESULT CALLBACK OverlayWindow::WndProcThunk(HWND hwnd, UINT msg, WPARAM wp,
                                             LPARAM lp) {
  OverlayWindow* self = nullptr;
  if (msg == WM_NCCREATE) {
    auto* cs = reinterpret_cast<CREATESTRUCT*>(lp);
    self = static_cast<OverlayWindow*>(cs->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
  } else {
    self = reinterpret_cast<OverlayWindow*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  }
  if (self) return self->WndProc(hwnd, msg, wp, lp);
  return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT OverlayWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
    case WM_PAINT: {
      PAINTSTRUCT ps;
      BeginPaint(hwnd, &ps);
      RenderFrame();
      EndPaint(hwnd, &ps);
      return 0;
    }
    case WM_HOTKEY:
      // Forwarded to App; wp is the hotkey id (HotkeyId).
      if (hotkeyCb_) hotkeyCb_(static_cast<int>(wp));
      return 0;
    case kTrayCallbackMsg:
      // Tray icon interaction; show context menu on right-click.
      if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
        tray_.ShowContextMenu(hwnd);
      }
      return 0;
    case WM_COMMAND: {
      const int id = LOWORD(wp);
      if ((id == HK_SETTINGS ||
           (id >= HK_TOGGLE_OVERLAY && id <= HK_QUIT)) && hotkeyCb_) {
        hotkeyCb_(id);
      }
      return 0;
    }
    case WM_TIMER:
      RequestRepaint();
      return 0;
    case WM_DISPLAYCHANGE:
    case WM_DPICHANGED: {
      HandleSizeChange();
      return 0;
    }
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

void OverlayWindow::HandleSizeChange() {
  if (!hwnd_) return;
  const int x = GetSystemMetrics(SM_XVIRTUALSCREEN);
  const int y = GetSystemMetrics(SM_YVIRTUALSCREEN);
  const int w = GetSystemMetrics(SM_CXVIRTUALSCREEN);
  const int h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
  SetWindowPos(hwnd_, HWND_TOPMOST, x, y, w, h,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  renderer_.Resize(hwnd_, w, h);
  RequestRepaint();
}
