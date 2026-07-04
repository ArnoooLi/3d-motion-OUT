#include "pch.h"
#include "clock_view.h"
#include <ctime>
#include <cwchar>

namespace {

ComPtr<IDWriteFactory> g_dwFactory;

IDWriteFactory* DWriteFactory() {
  if (!g_dwFactory) {
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                        &g_dwFactory);
  }
  return g_dwFactory.Get();
}

std::wstring FormatTime(ClockFormat fmt) {
  time_t now = std::time(nullptr);
  struct tm lt {};
  localtime_s(&lt, &now);
  wchar_t buf[32] = {};
  switch (fmt) {
    case ClockFormat::HH_mm:
      swprintf_s(buf, L"%02d:%02d", lt.tm_hour, lt.tm_min);
      break;
    case ClockFormat::HH_mm_ss:
      swprintf_s(buf, L"%02d:%02d:%02d", lt.tm_hour, lt.tm_min, lt.tm_sec);
      break;
    case ClockFormat::h_mm_am_pm: {
      int h12 = lt.tm_hour % 12;
      if (h12 == 0) h12 = 12;
      swprintf_s(buf, L"%d:%02d %ls", h12, lt.tm_min,
                 lt.tm_hour < 12 ? L"am" : L"pm");
      break;
    }
  }
  return buf;
}

}  // namespace

void DrawClock(ID2D1RenderTarget* rt, const ClockParams& p) {
  if (!p.enabled || !rt) return;

  IDWriteFactory* factory = DWriteFactory();
  if (!factory) return;

  const std::wstring text = FormatTime(p.format);

  ComPtr<IDWriteTextFormat> format;
  if (FAILED(factory->CreateTextFormat(
          p.fontFamily.c_str(), nullptr, DWRITE_FONT_WEIGHT_NORMAL,
          DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, p.fontSize,
          L"", &format))) {
    return;
  }
  format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
  format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

  // Measure the text so the draw rect is tight (avoids clipping).
  ComPtr<IDWriteTextLayout> layout;
  factory->CreateTextLayout(text.c_str(), (UINT32)text.size(), format.Get(),
                            2000.0f, 200.0f, &layout);
  DWRITE_TEXT_METRICS metrics{};
  if (layout) layout->GetMetrics(&metrics);

  const D2D1_RECT_F rc = D2D1::RectF(
      static_cast<float>(p.x), static_cast<float>(p.y),
      static_cast<float>(p.x) + metrics.width,
      static_cast<float>(p.y) + metrics.height);

  const Color c = ResolveColor(p.colorPreset, p.customColor);
  const float alpha = std::clamp(c.a * p.opacity, 0.0f, 1.0f);
  const D2D1::ColorF color(c.r, c.g, c.b, alpha);

  ComPtr<ID2D1SolidColorBrush> brush;
  if (FAILED(rt->CreateSolidColorBrush(color, &brush))) return;

  rt->DrawTextW(text.c_str(), (UINT32)text.size(), format.Get(), rc,
                brush.Get());
}
