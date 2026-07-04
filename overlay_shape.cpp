#include "pch.h"
#include "overlay_shape.h"

namespace {

void FillTriangle(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* brush,
                  D2D1_POINT_2F a, D2D1_POINT_2F b, D2D1_POINT_2F c) {
  ComPtr<ID2D1Factory> factory;
  rt->GetFactory(&factory);
  if (!factory) return;
  ComPtr<ID2D1PathGeometry> geo;
  if (FAILED(factory->CreatePathGeometry(&geo))) return;
  ComPtr<ID2D1GeometrySink> sink;
  if (FAILED(geo->Open(&sink))) return;
  sink->BeginFigure(a, D2D1_FIGURE_BEGIN_FILLED);
  sink->AddLine(b);
  sink->AddLine(c);
  sink->EndFigure(D2D1_FIGURE_END_CLOSED);
  sink->Close();
  rt->FillGeometry(geo.Get(), brush);
}

}  // namespace

void DrawOverlay(ID2D1RenderTarget* rt, const OverlayParams& p) {
  if (!p.enabled || !rt) return;

  D2D1_SIZE_F target = rt->GetSize();
  float regionX = 0.0f, regionY = 0.0f;
  float regionW = target.width;
  float regionH = target.height;
  switch (p.split) {
    case SplitMode::Vertical:
      regionW = target.width * 0.5f;
      break;
    case SplitMode::Horizontal:
      regionH = target.height * 0.5f;
      break;
    case SplitMode::None:
    default:
      break;
  }

  const float centerX = regionX + regionW * 0.5f;
  const float centerY = regionY + regionH * 0.5f;

  float lenH = 0.0f, lenV = 0.0f;
  if (p.mode == DisplayMode::Stretch) {
    lenH = regionW * 0.5f;
    lenV = regionH * 0.5f;
  } else {
    const float scale = SizeLevelToScale(p.size);
    lenH = regionW * scale;
    lenV = regionH * scale;
  }
  lenH = (std::min)(lenH, regionW * 0.5f);
  lenV = (std::min)(lenV, regionH * 0.5f);

  const float armW = (std::max)(4.0f, (std::min)(lenH, lenV) * 0.25f);

  const Color c = ResolveColor(p.colorPreset, p.customColor);
  const float alpha = std::clamp(c.a * p.opacity, 0.0f, 1.0f);
  const D2D1::ColorF fillColor(c.r, c.g, c.b, alpha);

  ComPtr<ID2D1SolidColorBrush> brush;
  if (FAILED(rt->CreateSolidColorBrush(fillColor, &brush))) return;

  const float left = regionX;
  const float right = regionX + regionW;
  const float top = regionY;
  const float bottom = regionY + regionH;

  switch (p.shape) {
    case OverlayShape::Triangle: {
      FillTriangle(rt, brush.Get(),
                   {centerX - armW, top}, {centerX + armW, top},
                   {centerX, top + lenV});
      FillTriangle(rt, brush.Get(),
                   {centerX - armW, bottom}, {centerX + armW, bottom},
                   {centerX, bottom - lenV});
      FillTriangle(rt, brush.Get(),
                   {left, centerY - armW}, {left, centerY + armW},
                   {left + lenH, centerY});
      FillTriangle(rt, brush.Get(),
                   {right, centerY - armW}, {right, centerY + armW},
                   {right - lenH, centerY});
      break;
    }
    case OverlayShape::Square: {
      rt->FillRectangle(D2D1::RectF(centerX - armW, top, centerX + armW, top + lenV), brush.Get());
      rt->FillRectangle(D2D1::RectF(centerX - armW, bottom - lenV, centerX + armW, bottom), brush.Get());
      rt->FillRectangle(D2D1::RectF(left, centerY - armW, left + lenH, centerY + armW), brush.Get());
      rt->FillRectangle(D2D1::RectF(right - lenH, centerY - armW, right, centerY + armW), brush.Get());
      break;
    }
    case OverlayShape::Line: {
      const float lw = (std::max)(2.0f, armW * 0.25f);
      rt->FillRectangle(D2D1::RectF(centerX - lw, top, centerX + lw, top + lenV), brush.Get());
      rt->FillRectangle(D2D1::RectF(centerX - lw, bottom - lenV, centerX + lw, bottom), brush.Get());
      rt->FillRectangle(D2D1::RectF(left, centerY - lw, left + lenH, centerY + lw), brush.Get());
      rt->FillRectangle(D2D1::RectF(right - lenH, centerY - lw, right, centerY + lw), brush.Get());
      break;
    }
    case OverlayShape::Flag: {
      const float poleW = (std::max)(3.0f, armW * 0.35f);
      rt->FillRectangle(D2D1::RectF(centerX - poleW, top, centerX + poleW, top + lenV), brush.Get());
      rt->FillRectangle(D2D1::RectF(centerX - poleW, top, centerX + armW, top + lenV * 0.6f), brush.Get());
      rt->FillRectangle(D2D1::RectF(centerX - poleW, bottom - lenV, centerX + poleW, bottom), brush.Get());
      rt->FillRectangle(D2D1::RectF(centerX - armW, bottom - lenV * 0.6f, centerX + poleW, bottom), brush.Get());
      rt->FillRectangle(D2D1::RectF(left, centerY - poleW, left + lenH, centerY + poleW), brush.Get());
      rt->FillRectangle(D2D1::RectF(left, centerY - poleW, left + lenH * 0.6f, centerY + armW), brush.Get());
      rt->FillRectangle(D2D1::RectF(right - lenH, centerY - poleW, right, centerY + poleW), brush.Get());
      rt->FillRectangle(D2D1::RectF(right - lenH * 0.6f, centerY - armW, right, centerY + poleW), brush.Get());
      break;
    }
  }
}
