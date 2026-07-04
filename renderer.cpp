#include "pch.h"
#include "renderer.h"

Renderer::~Renderer() {
  DiscardSizeResources();
}

bool Renderer::Initialize() {
  HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
                                 __uuidof(ID2D1Factory), &d2dFactory_);
  if (FAILED(hr)) return false;

  hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                        IID_PPV_ARGS(&wicFactory_));
  if (FAILED(hr)) return false;
  return true;
}

bool Renderer::Resize(HWND hwnd, int width, int height) {
  if (hwnd_ == hwnd && width_ == width && height_ == height && rt_) {
    return true;  // already sized for this
  }
  hwnd_ = hwnd;
  width_ = width;
  height_ = height;
  return CreateSizeResources();
}

void Renderer::DiscardSizeResources() {
  rt_.Reset();
  wicBitmap_.Reset();
  if (hdcMem_ && oldBmp_) {
    SelectObject(hdcMem_, oldBmp_);
    oldBmp_ = nullptr;
  }
  if (hdcMem_) { DeleteDC(hdcMem_); hdcMem_ = nullptr; }
  if (dib_) { DeleteObject(dib_); dib_ = nullptr; }
  dibBits_ = nullptr;
}

bool Renderer::CreateSizeResources() {
  DiscardSizeResources();
  if (width_ <= 0 || height_ <= 0 || !wicFactory_ || !d2dFactory_) return false;

  // WIC bitmap: 32bpp premultiplied BGRA (matches D2D + UpdateLayeredWindow).
  HRESULT hr = wicFactory_->CreateBitmap(
      width_, height_, GUID_WICPixelFormat32bppPBGRA,
      WICBitmapCacheOnDemand, &wicBitmap_);
  if (FAILED(hr)) return false;

  // D2D render target bound to the WIC bitmap.
  D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
      D2D1_RENDER_TARGET_TYPE_DEFAULT,
      D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                        D2D1_ALPHA_MODE_PREMULTIPLIED),
      0, 0, D2D1_RENDER_TARGET_USAGE_NONE, D2D1_FEATURE_LEVEL_DEFAULT);
  hr = d2dFactory_->CreateWicBitmapRenderTarget(wicBitmap_.Get(), props, &rt_);
  if (FAILED(hr)) return false;
  rt_->SetDpi(96.0f, 96.0f);  // operate in raw pixels; DPI handled at layout time

  // 32bpp top-down DIB section mirroring the WIC bitmap layout.
  BITMAPINFO bi = {};
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = width_;
  bi.bmiHeader.biHeight = -height_;  // negative => top-down
  bi.bmiHeader.biPlanes = 1;
  bi.bmiHeader.biBitCount = 32;
  bi.bmiHeader.biCompression = BI_RGB;
  dib_ = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &dibBits_, nullptr, 0);
  if (!dib_) return false;
  hdcMem_ = CreateCompatibleDC(nullptr);
  oldBmp_ = (HBITMAP)SelectObject(hdcMem_, dib_);
  return true;
}

bool Renderer::BeginDraw() {
  if (!rt_) return false;
  rt_->BeginDraw();
  rt_->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));  // fully transparent
  return true;
}

void Renderer::EndDraw() {
  if (!rt_ || !wicBitmap_ || !hdcMem_ || !dibBits_ || !hwnd_) return;

  HRESULT hr = rt_->EndDraw();
  if (FAILED(hr)) {
    DiscardSizeResources();  // rebuild on next Resize/BeginDraw
    return;
  }

  // Copy WIC bitmap pixels into the DIB section.
  WICRect lockRect = { 0, 0, width_, height_ };
  ComPtr<IWICBitmapLock> lock;
  if (SUCCEEDED(wicBitmap_->Lock(&lockRect, WICBitmapLockRead, &lock))) {
    UINT srcStride = 0, srcSize = 0;
    BYTE* src = nullptr;
    lock->GetStride(&srcStride);
    lock->GetDataPointer(&srcSize, &src);
    if (src) {
      const UINT dstStride = (UINT)width_ * 4u;
      BYTE* dst = static_cast<BYTE*>(dibBits_);
      if (srcStride == dstStride) {
        memcpy(dst, src, (size_t)srcStride * (size_t)height_);
      } else {
        for (int y = 0; y < height_; ++y) {
          memcpy(dst + (size_t)y * dstStride, src + (size_t)y * srcStride,
                 dstStride);
        }
      }
    }
  }

  // Submit the composed frame to the layered window with per-pixel alpha.
  HDC hdcScreen = GetDC(nullptr);
  if (hdcScreen) {
    RECT rc;
    GetWindowRect(hwnd_, &rc);
    POINT ptPos = { rc.left, rc.top };
    POINT ptSrc = { 0, 0 };
    SIZE  sz = { width_, height_ };
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(hwnd_, hdcScreen, &ptPos, &sz, hdcMem_, &ptSrc, 0,
                        &blend, ULW_ALPHA);
    ReleaseDC(nullptr, hdcScreen);
  }
}
