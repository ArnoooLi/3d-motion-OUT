#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

// Windows core
#include <windows.h>
#include <windowsx.h>

// Desktop Window Manager
#include <dwmapi.h>

// Direct3D 11
#include <d3d11.h>
#include <dxgi1_3.h>

// Direct2D
#include <d2d1_3.h>

// DirectWrite
#include <dwrite_3.h>

// WIC (bitmap pixel access for UpdateLayeredWindow)
#include <wincodec.h>

// Shell / common controls
#include <shellapi.h>
#include <commctrl.h>
#include <shlwapi.h>

// COM smart pointer
#include <wrl/client.h>

// C++ standard
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <atomic>
#include <chrono>
#include <mutex>

template <typename T>
using ComPtr = Microsoft::WRL::ComPtr<T>;
