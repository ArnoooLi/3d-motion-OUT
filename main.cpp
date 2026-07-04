#include "pch.h"
#include "app.h"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR cmdLine, int showCmd) {
  // COM is required for Direct2D / WIC / shell APIs.
  if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
    return 1;
  }

  int exitCode = 0;
  {
    App app;
    if (app.Initialize(hInstance, cmdLine, showCmd)) {
      exitCode = app.Run();
    }
  }

  CoUninitialize();
  return exitCode;
}
