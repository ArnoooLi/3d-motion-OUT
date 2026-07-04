#include "pch.h"
#include "app.h"
#include "overlay_shape.h"
#include "crosshair.h"
#include "clock_view.h"
#include "config.h"
#include "settings_dialog.h"

App::~App() {
  hotkeys_.UnregisterAll();
  if (!configPath_.empty()) {
    SaveConfig(configPath_, overlay_, crosshair_, clock_);
  }
  if (window_.Hwnd()) DestroyWindow(window_.Hwnd());
}

bool App::Initialize(HINSTANCE hInstance, LPWSTR /*cmdLine*/, int /*showCmd*/) {
  instance_ = hInstance;

  if (!window_.Create(hInstance)) {
    return false;
  }

  // Load persisted config.
  configPath_ = ConfigPath();
  LoadConfig(configPath_, overlay_, crosshair_, clock_);

  window_.SetPaintCallback([this](ID2D1RenderTarget* rt) {
    DrawFrame(rt);
  });
  window_.SetHotkeyCallback([this](int id) { OnHotkey(id); });
  hotkeys_.RegisterAll(window_.Hwnd());

  // WM_TIMER cadence follows the clock state (see UpdateTimer).
  UpdateTimer();
  window_.Show(true);
  window_.RequestRepaint();
  return true;
}

int App::Run() {
  MSG msg;
  while (GetMessage(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }
  return static_cast<int>(msg.wParam);
}

void App::Quit() {
  if (quitting_) return;
  quitting_ = true;
  if (window_.Hwnd()) DestroyWindow(window_.Hwnd());
}

void App::DrawFrame(ID2D1RenderTarget* rt) {
  DrawOverlay(rt, overlay_);
  DrawCrosshair(rt, crosshair_);
  DrawClock(rt, clock_);
}

void App::OnHotkey(int id) {
  switch (id) {
    case HK_TOGGLE_OVERLAY:
      overlay_.enabled = !overlay_.enabled;
      break;
    case HK_TOGGLE_CROSSHAIR:
      crosshair_.enabled = !crosshair_.enabled;
      break;
    case HK_TOGGLE_CLOCK:
      clock_.enabled = !clock_.enabled;
      UpdateTimer();
      break;
    case HK_CYCLE_SPLIT: {
      int s = (static_cast<int>(overlay_.split) + 1) % 3;
      overlay_.split = static_cast<SplitMode>(s);
      crosshair_.split = overlay_.split;
      break;
    }
    case HK_COLOR_RED:
      overlay_.colorPreset = ColorPreset::Red;
      crosshair_.colorPreset = ColorPreset::Red;
      break;
    case HK_COLOR_GREEN:
      overlay_.colorPreset = ColorPreset::Green;
      crosshair_.colorPreset = ColorPreset::Green;
      break;
    case HK_COLOR_YELLOW:
      overlay_.colorPreset = ColorPreset::Yellow;
      crosshair_.colorPreset = ColorPreset::Yellow;
      break;
    case HK_COLOR_CUSTOM:
      overlay_.colorPreset = ColorPreset::Custom;
      crosshair_.colorPreset = ColorPreset::Custom;
      break;
    case HK_QUIT:
      Quit();
      return;
    case HK_SETTINGS: {
      SettingsResult r = ShowSettingsDialog(
          window_.Hwnd(), overlay_, crosshair_, clock_, IsAutoStart());
      if (r.applied) {
        overlay_ = r.overlay;
        crosshair_ = r.crosshair;
        clock_ = r.clock;
        if (r.autoStart != IsAutoStart()) SetAutoStart(r.autoStart);
        if (!configPath_.empty()) {
          SaveConfig(configPath_, overlay_, crosshair_, clock_);
        }
        UpdateTimer();
        window_.RequestRepaint();
      }
      return;
    }
    default:
      return;
  }
  // Persist the change and repaint.
  if (!configPath_.empty()) {
    SaveConfig(configPath_, overlay_, crosshair_, clock_);
  }
  window_.RequestRepaint();
}

void App::UpdateTimer() {
  UINT interval = 0;
  if (clock_.enabled) {
    interval = (clock_.format == ClockFormat::HH_mm_ss) ? 1000u : 30000u;
  }
  if (interval > 0) {
    SetTimer(window_.Hwnd(), 1, interval, nullptr);
  } else {
    KillTimer(window_.Hwnd(), 1);
  }
}
