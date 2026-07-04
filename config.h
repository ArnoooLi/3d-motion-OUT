#pragma once
#include "pch.h"
#include "types.h"

// Returns the full path to the config file.
std::wstring ConfigPath();

void SaveConfig(const std::wstring& path,
                const OverlayParams& overlay,
                const CrosshairParams& crosshair,
                const ClockParams& clock);

// Reads the config; missing keys keep their current values.
void LoadConfig(const std::wstring& path,
                OverlayParams& overlay,
                CrosshairParams& crosshair,
                ClockParams& clock);

// Windows startup (HKCU\...\Run registry key).
void SetAutoStart(bool enable);
bool IsAutoStart();
