#pragma once
#include "pch.h"

class Renderer {
 public:
  Renderer() = default;
  ~Renderer();

  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;

  // Initialize Direct2D + WIC factories.
  bool Initialize();

  // Bind the renderer to the layered window and (re)allocate per-size
  // resources for the given pixel size.
  bool Resize(HWND hwnd, int width, int height);

  // Begin a draw cycle. Target() is valid afterwards.
  bool BeginDraw();

  // The Direct2D render target for draw calls.
  ID2D1RenderTarget* Target() { return rt_.Get(); }

  // End the draw cycle and submit to the layered window.
  void EndDraw();

  int Width() const { return width_; }
  int Height() const { return height_; }

 private:
  bool CreateSizeResources();   // WIC bitmap + DIB section for current size
  void DiscardSizeResources();

  // Device-independent
  ComPtr<ID2D1Factory> d2dFactory_;
  ComPtr<IWICImagingFactory> wicFactory_;

  // Per-size
  HWND hwnd_ = nullptr;
  int width_ = 0;
  int height_ = 0;
  ComPtr<IWICBitmap> wicBitmap_;
  ComPtr<ID2D1RenderTarget> rt_;
  HDC hdcMem_ = nullptr;        // memory DC holding the DIB
  HBITMAP dib_ = nullptr;       // 32bpp DIB section
  HBITMAP oldBmp_ = nullptr;    // previous selection in hdcMem_
  void* dibBits_ = nullptr;     // pointer to DIB pixels
};
