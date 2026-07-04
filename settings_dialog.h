#pragma once
#include "pch.h"
#include "types.h"

struct SettingsResult {
  bool applied = false;        // true if user clicked OK
  OverlayParams overlay;
  CrosshairParams crosshair;
  ClockParams clock;
  bool autoStart = false;
};

// Show the modal settings dialog.
SettingsResult ShowSettingsDialog(HWND parent,
                                  const OverlayParams& overlay,
                                  const CrosshairParams& crosshair,
                                  const ClockParams& clock,
                                  bool autoStart);
