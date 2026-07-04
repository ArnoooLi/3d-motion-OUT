#include "pch.h"
#include "config.h"
#include <shlobj.h>

std::wstring ConfigPath() {
  wchar_t appdata[MAX_PATH] = {};
  if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0,
                                 appdata))) {
    std::wstring dir = std::wstring(appdata) + L"\\MotionSicknessOverlay";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\config.ini";
  }
  return L"config.ini";
}

namespace {

void WriteInt(const wchar_t* file, const wchar_t* sec, const wchar_t* key,
               int v) {
  wchar_t buf[32];
  swprintf_s(buf, L"%d", v);
  WritePrivateProfileStringW(sec, key, buf, file);
}

void WriteFloat(const wchar_t* file, const wchar_t* sec, const wchar_t* key,
                float v) {
  wchar_t buf[32];
  swprintf_s(buf, L"%.4f", v);
  WritePrivateProfileStringW(sec, key, buf, file);
}

void WriteStr(const wchar_t* file, const wchar_t* sec, const wchar_t* key,
              const std::wstring& v) {
  WritePrivateProfileStringW(sec, key, v.c_str(), file);
}

int ReadInt(const wchar_t* file, const wchar_t* sec, const wchar_t* key,
            int def) {
  return GetPrivateProfileIntW(sec, key, def, file);
}

float ReadFloat(const wchar_t* file, const wchar_t* sec, const wchar_t* key,
                float def) {
  wchar_t defBuf[32];
  swprintf_s(defBuf, L"%.4f", def);
  wchar_t out[32];
  GetPrivateProfileStringW(sec, key, defBuf, out, 32, file);
  return static_cast<float>(_wtof(out));
}

std::wstring ReadStr(const wchar_t* file, const wchar_t* sec,
                     const wchar_t* key, const std::wstring& def) {
  wchar_t out[MAX_PATH];
  GetPrivateProfileStringW(sec, key, def.c_str(), out, MAX_PATH, file);
  return out;
}

void SaveColor(const wchar_t* file, const wchar_t* sec, const Color& c) {
  WriteFloat(file, sec, L"ColorR", c.r);
  WriteFloat(file, sec, L"ColorG", c.g);
  WriteFloat(file, sec, L"ColorB", c.b);
  WriteFloat(file, sec, L"ColorA", c.a);
}

Color LoadColor(const wchar_t* file, const wchar_t* sec, const Color& def) {
  Color c;
  c.r = ReadFloat(file, sec, L"ColorR", def.r);
  c.g = ReadFloat(file, sec, L"ColorG", def.g);
  c.b = ReadFloat(file, sec, L"ColorB", def.b);
  c.a = ReadFloat(file, sec, L"ColorA", def.a);
  return c;
}

}  // namespace

void SaveConfig(const std::wstring& path, const OverlayParams& o,
                const CrosshairParams& c, const ClockParams& k) {
  const wchar_t* P = path.c_str();

  WriteInt(P, L"Overlay", L"Enabled", o.enabled ? 1 : 0);
  WriteInt(P, L"Overlay", L"Shape", static_cast<int>(o.shape));
  WriteInt(P, L"Overlay", L"Aspect", static_cast<int>(o.aspect));
  WriteInt(P, L"Overlay", L"Size", static_cast<int>(o.size));
  WriteInt(P, L"Overlay", L"Mode", static_cast<int>(o.mode));
  WriteInt(P, L"Overlay", L"Split", static_cast<int>(o.split));
  WriteInt(P, L"Overlay", L"ColorPreset", static_cast<int>(o.colorPreset));
  SaveColor(P, L"Overlay", o.customColor);
  WriteFloat(P, L"Overlay", L"Opacity", o.opacity);

  WriteInt(P, L"Crosshair", L"Enabled", c.enabled ? 1 : 0);
  WriteInt(P, L"Crosshair", L"Shape", static_cast<int>(c.shape));
  WriteInt(P, L"Crosshair", L"Aspect", static_cast<int>(c.aspect));
  WriteInt(P, L"Crosshair", L"Size", static_cast<int>(c.size));
  WriteInt(P, L"Crosshair", L"Split", static_cast<int>(c.split));
  WriteInt(P, L"Crosshair", L"ColorPreset", static_cast<int>(c.colorPreset));
  SaveColor(P, L"Crosshair", c.customColor);
  WriteFloat(P, L"Crosshair", L"Opacity", c.opacity);

  WriteInt(P, L"Clock", L"Enabled", k.enabled ? 1 : 0);
  WriteInt(P, L"Clock", L"Format", static_cast<int>(k.format));
  WriteInt(P, L"Clock", L"ColorPreset", static_cast<int>(k.colorPreset));
  SaveColor(P, L"Clock", k.customColor);
  WriteFloat(P, L"Clock", L"Opacity", k.opacity);
  WriteFloat(P, L"Clock", L"FontSize", k.fontSize);
  WriteStr(P, L"Clock", L"FontFamily", k.fontFamily);
  WriteInt(P, L"Clock", L"X", k.x);
  WriteInt(P, L"Clock", L"Y", k.y);
}

void LoadConfig(const std::wstring& path, OverlayParams& o, CrosshairParams& c,
                ClockParams& k) {
  const wchar_t* P = path.c_str();

  o.enabled = ReadInt(P, L"Overlay", L"Enabled", o.enabled ? 1 : 0) != 0;
  o.shape = static_cast<OverlayShape>(
      ReadInt(P, L"Overlay", L"Shape", static_cast<int>(o.shape)));
  o.aspect = static_cast<AspectRatio>(
      ReadInt(P, L"Overlay", L"Aspect", static_cast<int>(o.aspect)));
  o.size = static_cast<SizeLevel>(
      ReadInt(P, L"Overlay", L"Size", static_cast<int>(o.size)));
  o.mode = static_cast<DisplayMode>(
      ReadInt(P, L"Overlay", L"Mode", static_cast<int>(o.mode)));
  o.split = static_cast<SplitMode>(
      ReadInt(P, L"Overlay", L"Split", static_cast<int>(o.split)));
  o.colorPreset = static_cast<ColorPreset>(
      ReadInt(P, L"Overlay", L"ColorPreset", static_cast<int>(o.colorPreset)));
  o.customColor = LoadColor(P, L"Overlay", o.customColor);
  o.opacity = ReadFloat(P, L"Overlay", L"Opacity", o.opacity);

  c.enabled = ReadInt(P, L"Crosshair", L"Enabled", c.enabled ? 1 : 0) != 0;
  c.shape = static_cast<CrosshairShape>(
      ReadInt(P, L"Crosshair", L"Shape", static_cast<int>(c.shape)));
  c.aspect = static_cast<AspectRatio>(
      ReadInt(P, L"Crosshair", L"Aspect", static_cast<int>(c.aspect)));
  c.size = static_cast<SizeLevel>(
      ReadInt(P, L"Crosshair", L"Size", static_cast<int>(c.size)));
  c.split = static_cast<SplitMode>(
      ReadInt(P, L"Crosshair", L"Split", static_cast<int>(c.split)));
  c.colorPreset = static_cast<ColorPreset>(ReadInt(
      P, L"Crosshair", L"ColorPreset", static_cast<int>(c.colorPreset)));
  c.customColor = LoadColor(P, L"Crosshair", c.customColor);
  c.opacity = ReadFloat(P, L"Crosshair", L"Opacity", c.opacity);

  k.enabled = ReadInt(P, L"Clock", L"Enabled", k.enabled ? 1 : 0) != 0;
  k.format = static_cast<ClockFormat>(
      ReadInt(P, L"Clock", L"Format", static_cast<int>(k.format)));
  k.colorPreset = static_cast<ColorPreset>(
      ReadInt(P, L"Clock", L"ColorPreset", static_cast<int>(k.colorPreset)));
  k.customColor = LoadColor(P, L"Clock", k.customColor);
  k.opacity = ReadFloat(P, L"Clock", L"Opacity", k.opacity);
  k.fontSize = ReadFloat(P, L"Clock", L"FontSize", k.fontSize);
  k.fontFamily = ReadStr(P, L"Clock", L"FontFamily", k.fontFamily);
  k.x = ReadInt(P, L"Clock", L"X", k.x);
  k.y = ReadInt(P, L"Clock", L"Y", k.y);
}

void SetAutoStart(bool enable) {
  const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
  const wchar_t* kAppName = L"MotionSicknessOverlay";
  if (enable) {
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &hKey) ==
        ERROR_SUCCESS) {
      wchar_t path[MAX_PATH];
      GetModuleFileNameW(nullptr, path, MAX_PATH);
      RegSetValueExW(hKey, kAppName, 0, REG_SZ,
                     reinterpret_cast<const BYTE*>(path),
                     static_cast<DWORD>((wcslen(path) + 1) * sizeof(wchar_t)));
      RegCloseKey(hKey);
    }
  } else {
    RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, kAppName);
  }
}

bool IsAutoStart() {
  const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
  const wchar_t* kAppName = L"MotionSicknessOverlay";
  HKEY hKey;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_READ, &hKey) ==
      ERROR_SUCCESS) {
    DWORD ret = RegQueryValueExW(hKey, kAppName, nullptr, nullptr, nullptr,
                                 nullptr);
    RegCloseKey(hKey);
    return ret == ERROR_SUCCESS;
  }
  return false;
}
