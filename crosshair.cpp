#include "pch.h"
#include "crosshair.h"

void DrawCrosshair(ID2D1RenderTarget* rt, const CrosshairParams& p) {
  if (!p.enabled || !rt) return;

  // Working sub-region from split mode.
  const D2D1_SIZE_F target = rt->GetSize();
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
  const float cx = regionX + regionW * 0.5f;
  const float cy = regionY + regionH * 0.5f;

  // Crosshair is smaller than the overlay: 0.3x the overlay scale.
  const float radius = std::max(4.0f, regionH * SizeLevelToScale(p.size) * 0.3f);
  const float thickness = std::max(1.0f, radius * 0.12f);

  const Color c = ResolveColor(p.colorPreset, p.customColor);
  const float alpha = std::clamp(c.a * p.opacity, 0.0f, 1.0f);
  const D2D1::ColorF color(c.r, c.g, c.b, alpha);

  ComPtr<ID2D1SolidColorBrush> brush;
  if (FAILED(rt->CreateSolidColorBrush(color, &brush))) return;

  switch (p.shape) {
    case CrosshairShape::Circle: {
      const D2D1_ELLIPSE el =
          D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius);
      rt->DrawEllipse(el, brush.Get(), thickness);
      break;
    }
    case CrosshairShape::Cross: {
      const D2D1_RECT_F h = D2D1::RectF(cx - radius, cy - thickness * 0.5f,
                                        cx + radius, cy + thickness * 0.5f);
      const D2D1_RECT_F v = D2D1::RectF(cx - thickness * 0.5f, cy - radius,
                                        cx + thickness * 0.5f, cy + radius);
      rt->FillRectangle(h, brush.Get());
      rt->FillRectangle(v, brush.Get());
      break;
    }
    case CrosshairShape::Dot: {
      const float dotR = std::max(2.0f, radius * 0.25f);
      const D2D1_ELLIPSE el =
          D2D1::Ellipse(D2D1::Point2F(cx, cy), dotR, dotR);
      rt->FillEllipse(el, brush.Get());
      break;
    }
  }
}
