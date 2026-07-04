#pragma once

// ---- Overlay shapes ----
enum class OverlayShape {
  Flag,
  Line,
  Square,
  Triangle,
};

// ---- Crosshair shapes ----
enum class CrosshairShape {
  Circle,
  Cross,
  Dot,
};

// ---- Aspect ratios ----
enum class AspectRatio {
  R_3_2,    // 1.5
  R_4_3,    // 1.333...
  R_16_10,  // 1.6
  R_16_9,   // 1.777...
  R_21_9,   // 2.333...
};

// ---- Size levels (6 steps, XS -> XXL) ----
enum class SizeLevel {
  XS,
  S,
  M,
  L,
  XL,
  XXL,
};

// ---- Overlay display mode ----
enum class DisplayMode {
  Windowed,
  Stretch,
};

// ---- Split screen mode ----
enum class SplitMode {
  None,
  Vertical,    // left half only
  Horizontal,  // top half only
};

// ---- Color presets ----
enum class ColorPreset {
  Red,
  Green,
  Yellow,
  Custom,
};

// ---- Clock time format ----
enum class ClockFormat {
  HH_mm,        // 24h, e.g. 09:05
  HH_mm_ss,     // 24h with seconds, e.g. 09:05:30
  h_mm_am_pm,   // 12h, e.g. 9:05 am
};

// ---- RGBA color, components normalized to 0..1 ----
struct Color {
  float r = 1.0f;
  float g = 1.0f;
  float b = 1.0f;
  float a = 1.0f;
};

// ---- Overlay parameters ----
struct OverlayParams {
  bool enabled = true;
  OverlayShape shape = OverlayShape::Flag;
  AspectRatio aspect = AspectRatio::R_16_9;
  SizeLevel size = SizeLevel::M;
  DisplayMode mode = DisplayMode::Windowed;
  SplitMode split = SplitMode::None;
  ColorPreset colorPreset = ColorPreset::Yellow;
  Color customColor{ 1.0f, 1.0f, 1.0f, 0.5f };
  float opacity = 0.5f;  // 0..1, applied on top of color alpha
};

// ---- Crosshair parameters ----
struct CrosshairParams {
  bool enabled = false;
  CrosshairShape shape = CrosshairShape::Cross;
  AspectRatio aspect = AspectRatio::R_16_9;
  SizeLevel size = SizeLevel::M;
  SplitMode split = SplitMode::None;
  ColorPreset colorPreset = ColorPreset::Green;
  Color customColor{ 0.0f, 1.0f, 0.0f, 1.0f };
  float opacity = 1.0f;
};

// ---- Clock parameters ----
struct ClockParams {
  bool enabled = false;
  ClockFormat format = ClockFormat::HH_mm;
  ColorPreset colorPreset = ColorPreset::Custom;
  Color customColor{ 1.0f, 1.0f, 1.0f, 1.0f };
  float opacity = 1.0f;
  float fontSize = 24.0f;
  std::wstring fontFamily = L"Segoe UI";
  int x = 20;
  int y = 20;
};

// ---- Helpers ----

inline float AspectRatioToFloat(AspectRatio ar) {
  switch (ar) {
    case AspectRatio::R_3_2:   return 3.0f / 2.0f;
    case AspectRatio::R_4_3:   return 4.0f / 3.0f;
    case AspectRatio::R_16_10: return 16.0f / 10.0f;
    case AspectRatio::R_16_9:  return 16.0f / 9.0f;
    case AspectRatio::R_21_9:  return 21.0f / 9.0f;
  }
  return 16.0f / 9.0f;
}

inline float SizeLevelToScale(SizeLevel s) {
  switch (s) {
    case SizeLevel::XS:  return 0.10f;
    case SizeLevel::S:   return 0.15f;
    case SizeLevel::M:   return 0.22f;
    case SizeLevel::L:   return 0.30f;
    case SizeLevel::XL:  return 0.42f;
    case SizeLevel::XXL: return 0.58f;
  }
  return 0.22f;
}

inline Color ResolveColor(ColorPreset preset, const Color& custom) {
  switch (preset) {
    case ColorPreset::Red:    return { 1.0f, 0.0f, 0.0f, 1.0f };
    case ColorPreset::Green:  return { 0.0f, 1.0f, 0.0f, 1.0f };
    case ColorPreset::Yellow: return { 1.0f, 1.0f, 0.0f, 1.0f };
    case ColorPreset::Custom: return custom;
  }
  return custom;
}
