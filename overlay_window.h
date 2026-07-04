#pragma once
#include "pch.h"
#include "renderer.h"
#include "tray.h"

class OverlayWindow {
 public:
  OverlayWindow() = default;
  ~OverlayWindow();

  bool Create(HINSTANCE hInstance);
  void Show(bool show);
  bool IsVisible() const { return visible_; }
  HWND Hwnd() const { return hwnd_; }

  // Mark the window as needing a repaint.
  void RequestRepaint();

  using PaintCallback = std::function<void(ID2D1RenderTarget*)>;
  void SetPaintCallback(PaintCallback cb) { paintCb_ = std::move(cb); }

  using HotkeyCallback = std::function<void(int)>;
  void SetHotkeyCallback(HotkeyCallback cb) { hotkeyCb_ = std::move(cb); }

  Renderer& GetRenderer() { return renderer_; }

 private:
  static LRESULT CALLBACK WndProcThunk(HWND, UINT, WPARAM, LPARAM);
  LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

  void HandleSizeChange();

  HWND hwnd_ = nullptr;
  HINSTANCE instance_ = nullptr;
  bool visible_ = false;
  Renderer renderer_;
  Tray tray_;

  void RenderFrame();
  PaintCallback paintCb_;
  HotkeyCallback hotkeyCb_;
};
