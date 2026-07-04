#include "pch.h"
#include "settings_dialog.h"
#include "config.h"
#include <commctrl.h>

namespace {

enum CtrlId {
  IDC_OV_SHAPE = 1001, IDC_OV_ASPECT, IDC_OV_SIZE, IDC_OV_MODE,
  IDC_OV_SPLIT, IDC_OV_COLOR, IDC_OV_OPACITY, IDC_OV_OPACITY_VAL,
  IDC_OV_RGB_R, IDC_OV_RGB_G, IDC_OV_RGB_B,
  IDC_CH_SHAPE, IDC_CH_SIZE, IDC_CH_COLOR, IDC_CH_OPACITY,
  IDC_CH_RGB_R, IDC_CH_RGB_G, IDC_CH_RGB_B,
  IDC_CLK_FORMAT, IDC_CLK_FONTSIZE, IDC_CLK_COLOR, IDC_CLK_OPACITY,
  IDC_CLK_X, IDC_CLK_Y,
  IDC_CLK_RGB_R, IDC_CLK_RGB_G, IDC_CLK_RGB_B,
  IDC_AUTOSTART,
};

struct DialogState {
  OverlayParams ov;
  CrosshairParams ch;
  ClockParams clk;
  bool autoStart;
  SettingsResult* result;
  HWND parent;
  HFONT font = nullptr;
  bool done = false;
};

HWND Lbl(HWND p, const wchar_t* t, int x, int y, int w = 50, int h = 16,
         int id = 0) {
  return CreateWindowW(L"STATIC", t, WS_CHILD | WS_VISIBLE, x, y, w, h, p,
                       (HMENU)(INT_PTR)id, nullptr, nullptr);
}
HWND Cb(HWND p, int id, int x, int y, int w) {
  return CreateWindowW(L"COMBOBOX", nullptr,
                       WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                       x, y, w, 220, p, (HMENU)(INT_PTR)id, nullptr, nullptr);
}
HWND Tb(HWND p, int id, int x, int y, int w) {
  return CreateWindowW(TRACKBAR_CLASSW, nullptr,
                       WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS, x, y, w, 18, p,
                       (HMENU)(INT_PTR)id, nullptr, nullptr);
}
HWND Ed(HWND p, int id, int x, int y, int w) {
  return CreateWindowW(L"EDIT", nullptr,
                       WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL
                           | ES_NUMBER,
                       x, y, w, 20, p, (HMENU)(INT_PTR)id, nullptr, nullptr);
}
void CbAdd(HWND cb, const wchar_t* s) { SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)s); }
void CbSel(HWND cb, int i) { SendMessageW(cb, CB_SETCURSEL, i, 0); }
int  CbIdx(HWND cb) {
  int i = (int)SendMessageW(cb, CB_GETCURSEL, 0, 0);
  return i < 0 ? 0 : i;
}
int  EdInt(HWND e) { wchar_t b[32]; GetWindowTextW(e, b, 32); return _wtoi(b); }

void FillCombo(HWND cb, std::initializer_list<const wchar_t*> items, int sel) {
  for (auto s : items) CbAdd(cb, s);
  CbSel(cb, sel);
}

void SetRgbEdits(HWND h, int idR, int idG, int idB, Color c) {
  SetWindowTextW(GetDlgItem(h, idR), std::to_wstring((int)(c.r * 255)).c_str());
  SetWindowTextW(GetDlgItem(h, idG), std::to_wstring((int)(c.g * 255)).c_str());
  SetWindowTextW(GetDlgItem(h, idB), std::to_wstring((int)(c.b * 255)).c_str());
}

Color ReadRgbEdits(HWND h, int idR, int idG, int idB) {
  int r = std::clamp(EdInt(GetDlgItem(h, idR)), 0, 255);
  int g = std::clamp(EdInt(GetDlgItem(h, idG)), 0, 255);
  int b = std::clamp(EdInt(GetDlgItem(h, idB)), 0, 255);
  return Color{r / 255.0f, g / 255.0f, b / 255.0f, 1.0f};
}

BOOL CALLBACK SetFontProc(HWND child, LPARAM lp) {
  SendMessageW(child, WM_SETFONT, (WPARAM)lp, TRUE);
  return TRUE;
}

void RgbRow(HWND h, int base, int y, int idR, int idG, int idB) {
  Lbl(h, L"R", base, y, 14, 16);
  Ed(h, idR, base + 16, y - 2, 30);
  Lbl(h, L"G", base + 56, y, 14, 16);
  Ed(h, idG, base + 72, y - 2, 30);
  Lbl(h, L"B", base + 112, y, 14, 16);
  Ed(h, idB, base + 128, y - 2, 30);
}

LRESULT CALLBACK DlgProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  DialogState* st = reinterpret_cast<DialogState*>(
      GetWindowLongPtrW(h, GWLP_USERDATA));
  switch (msg) {
    case WM_CREATE: {
      auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
      st = static_cast<DialogState*>(cs->lpCreateParams);
      SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
      HINSTANCE inst = cs->hInstance;

      st->font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"微软雅黑");
      SendMessageW(h, WM_SETFONT, (WPARAM)st->font, TRUE);

      CreateWindowW(L"BUTTON", L"叠加层 (Overlay)", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                    5, 5, 360, 160, h, nullptr, inst, nullptr);
      Lbl(h, L"形状", 20, 28); FillCombo(Cb(h, IDC_OV_SHAPE, 70, 26, 90),
          {L"旗帜", L"线条", L"方块", L"三角形"}, (int)st->ov.shape);
      Lbl(h, L"宽高比", 180, 28, 45); FillCombo(Cb(h, IDC_OV_ASPECT, 230, 26, 125),
          {L"3:2", L"4:3", L"16:10", L"16:9", L"21:9"}, (int)st->ov.aspect);
      Lbl(h, L"尺寸", 20, 53); FillCombo(Cb(h, IDC_OV_SIZE, 70, 51, 90),
          {L"XS", L"S", L"M", L"L", L"XL", L"XXL"}, (int)st->ov.size);
      Lbl(h, L"模式", 180, 53, 45); FillCombo(Cb(h, IDC_OV_MODE, 230, 51, 125),
          {L"窗口", L"拉伸"}, (int)st->ov.mode);
      Lbl(h, L"分屏", 20, 78); FillCombo(Cb(h, IDC_OV_SPLIT, 70, 76, 90),
          {L"无", L"垂直", L"水平"}, (int)st->ov.split);
      Lbl(h, L"颜色", 180, 78, 45); FillCombo(Cb(h, IDC_OV_COLOR, 230, 76, 125),
          {L"红色", L"绿色", L"黄色", L"自定义"}, (int)st->ov.colorPreset);
      Lbl(h, L"不透明度", 20, 103, 50);
      HWND tbOv = Tb(h, IDC_OV_OPACITY, 80, 101, 180);
      SendMessageW(tbOv, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
      SendMessageW(tbOv, TBM_SETPOS, TRUE, (int)(st->ov.opacity * 100));
      Lbl(h, L"", 270, 103, 40, 16, IDC_OV_OPACITY_VAL);
      RgbRow(h, 20, 128, IDC_OV_RGB_R, IDC_OV_RGB_G, IDC_OV_RGB_B);
      SetRgbEdits(h, IDC_OV_RGB_R, IDC_OV_RGB_G, IDC_OV_RGB_B, st->ov.customColor);

      CreateWindowW(L"BUTTON", L"准星 (Crosshair)", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                    5, 170, 360, 115, h, nullptr, inst, nullptr);
      Lbl(h, L"形状", 20, 198); FillCombo(Cb(h, IDC_CH_SHAPE, 70, 196, 90),
          {L"圆形", L"十字", L"圆点"}, (int)st->ch.shape);
      Lbl(h, L"尺寸", 180, 198, 45); FillCombo(Cb(h, IDC_CH_SIZE, 230, 196, 125),
          {L"XS", L"S", L"M", L"L", L"XL", L"XXL"}, (int)st->ch.size);
      Lbl(h, L"颜色", 20, 223, 45); FillCombo(Cb(h, IDC_CH_COLOR, 70, 221, 90),
          {L"红色", L"绿色", L"黄色", L"自定义"}, (int)st->ch.colorPreset);
      Lbl(h, L"不透明度", 20, 248, 50);
      HWND tbCh = Tb(h, IDC_CH_OPACITY, 80, 246, 180);
      SendMessageW(tbCh, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
      SendMessageW(tbCh, TBM_SETPOS, TRUE, (int)(st->ch.opacity * 100));
      RgbRow(h, 20, 273, IDC_CH_RGB_R, IDC_CH_RGB_G, IDC_CH_RGB_B);
      SetRgbEdits(h, IDC_CH_RGB_R, IDC_CH_RGB_G, IDC_CH_RGB_B, st->ch.customColor);

      CreateWindowW(L"BUTTON", L"时钟 (Clock)", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                    5, 295, 360, 135, h, nullptr, inst, nullptr);
      Lbl(h, L"格式", 20, 323); FillCombo(Cb(h, IDC_CLK_FORMAT, 70, 321, 90),
          {L"HH:mm", L"HH:mm:ss", L"h:mm am/pm"}, (int)st->clk.format);
      Lbl(h, L"字号", 180, 323, 45);
      HWND edFont = Ed(h, IDC_CLK_FONTSIZE, 230, 321, 40);
      SetWindowTextW(edFont, std::to_wstring((int)st->clk.fontSize).c_str());
      Lbl(h, L"颜色", 20, 348, 45); FillCombo(Cb(h, IDC_CLK_COLOR, 70, 346, 90),
          {L"红色", L"绿色", L"黄色", L"自定义"}, (int)st->clk.colorPreset);
      Lbl(h, L"不透明度", 20, 373, 50);
      HWND tbClk = Tb(h, IDC_CLK_OPACITY, 80, 371, 180);
      SendMessageW(tbClk, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
      SendMessageW(tbClk, TBM_SETPOS, TRUE, (int)(st->clk.opacity * 100));
      Lbl(h, L"X", 270, 373, 12);
      HWND edX = Ed(h, IDC_CLK_X, 285, 371, 30);
      SetWindowTextW(edX, std::to_wstring(st->clk.x).c_str());
      Lbl(h, L"Y", 325, 373, 12);
      HWND edY = Ed(h, IDC_CLK_Y, 340, 371, 30);
      SetWindowTextW(edY, std::to_wstring(st->clk.y).c_str());
      RgbRow(h, 20, 398, IDC_CLK_RGB_R, IDC_CLK_RGB_G, IDC_CLK_RGB_B);
      SetRgbEdits(h, IDC_CLK_RGB_R, IDC_CLK_RGB_G, IDC_CLK_RGB_B, st->clk.customColor);

      HWND cbAuto = CreateWindowW(L"BUTTON", L"开机自启",
          WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 10, 440, 180, 20, h,
          (HMENU)(INT_PTR)IDC_AUTOSTART, inst, nullptr);
      SendMessageW(cbAuto, BM_SETCHECK, st->autoStart ? BST_CHECKED : BST_UNCHECKED, 0);

      CreateWindowW(L"BUTTON", L"确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
          240, 440, 60, 24, h, (HMENU)IDOK, inst, nullptr);
      CreateWindowW(L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
          310, 440, 60, 24, h, (HMENU)IDCANCEL, inst, nullptr);

      EnumChildWindows(h, SetFontProc, (LPARAM)st->font);

      wchar_t b[16]; swprintf_s(b, L"%d%%", (int)(st->ov.opacity * 100));
      SetWindowTextW(GetDlgItem(h, IDC_OV_OPACITY_VAL), b);
      return 0;
    }
    case WM_HSCROLL: {
      if ((HWND)lp == GetDlgItem(h, IDC_OV_OPACITY)) {
        int v = (int)SendMessageW((HWND)lp, TBM_GETPOS, 0, 0);
        wchar_t b[16]; swprintf_s(b, L"%d%%", v);
        SetWindowTextW(GetDlgItem(h, IDC_OV_OPACITY_VAL), b);
      }
      return 0;
    }
    case WM_COMMAND: {
      const int id = LOWORD(wp);
      if (id == IDOK) {
        st->result->applied = true;
        st->result->overlay = st->ov;
        st->result->crosshair = st->ch;
        st->result->clock = st->clk;
        st->result->autoStart = st->autoStart;

        st->result->overlay.shape = (OverlayShape)CbIdx(GetDlgItem(h, IDC_OV_SHAPE));
        st->result->overlay.aspect = (AspectRatio)CbIdx(GetDlgItem(h, IDC_OV_ASPECT));
        st->result->overlay.size = (SizeLevel)CbIdx(GetDlgItem(h, IDC_OV_SIZE));
        st->result->overlay.mode = (DisplayMode)CbIdx(GetDlgItem(h, IDC_OV_MODE));
        st->result->overlay.split = (SplitMode)CbIdx(GetDlgItem(h, IDC_OV_SPLIT));
        st->result->overlay.colorPreset = (ColorPreset)CbIdx(GetDlgItem(h, IDC_OV_COLOR));
        st->result->overlay.opacity = SendMessageW(GetDlgItem(h, IDC_OV_OPACITY), TBM_GETPOS, 0, 0) / 100.0f;
        if (st->result->overlay.colorPreset == ColorPreset::Custom)
          st->result->overlay.customColor = ReadRgbEdits(h, IDC_OV_RGB_R, IDC_OV_RGB_G, IDC_OV_RGB_B);

        st->result->crosshair.shape = (CrosshairShape)CbIdx(GetDlgItem(h, IDC_CH_SHAPE));
        st->result->crosshair.size = (SizeLevel)CbIdx(GetDlgItem(h, IDC_CH_SIZE));
        st->result->crosshair.colorPreset = (ColorPreset)CbIdx(GetDlgItem(h, IDC_CH_COLOR));
        st->result->crosshair.opacity = SendMessageW(GetDlgItem(h, IDC_CH_OPACITY), TBM_GETPOS, 0, 0) / 100.0f;
        if (st->result->crosshair.colorPreset == ColorPreset::Custom)
          st->result->crosshair.customColor = ReadRgbEdits(h, IDC_CH_RGB_R, IDC_CH_RGB_G, IDC_CH_RGB_B);

        st->result->clock.format = (ClockFormat)CbIdx(GetDlgItem(h, IDC_CLK_FORMAT));
        st->result->clock.colorPreset = (ColorPreset)CbIdx(GetDlgItem(h, IDC_CLK_COLOR));
        int fs = EdInt(GetDlgItem(h, IDC_CLK_FONTSIZE));
        st->result->clock.fontSize = (fs < 6) ? 6.0f : (fs > 200) ? 200.0f : (float)fs;
        st->result->clock.opacity = SendMessageW(GetDlgItem(h, IDC_CLK_OPACITY), TBM_GETPOS, 0, 0) / 100.0f;
        st->result->clock.x = EdInt(GetDlgItem(h, IDC_CLK_X));
        st->result->clock.y = EdInt(GetDlgItem(h, IDC_CLK_Y));
        if (st->result->clock.colorPreset == ColorPreset::Custom)
          st->result->clock.customColor = ReadRgbEdits(h, IDC_CLK_RGB_R, IDC_CLK_RGB_G, IDC_CLK_RGB_B);

        st->result->autoStart = SendMessageW(GetDlgItem(h, IDC_AUTOSTART), BM_GETCHECK, 0, 0) == BST_CHECKED;
        DestroyWindow(h);
        return 0;
      } else if (id == IDCANCEL) {
        DestroyWindow(h);
        return 0;
      }
      break;
    }
    case WM_DESTROY: {
      EnableWindow(st->parent, TRUE);
      SetForegroundWindow(st->parent);
      st->done = true;
      if (st->font) { DeleteObject(st->font); st->font = nullptr; }
      return 0;
    }
  }
  return DefWindowProcW(h, msg, wp, lp);
}

}  // namespace

SettingsResult ShowSettingsDialog(HWND parent, const OverlayParams& overlay,
                                  const CrosshairParams& crosshair,
                                  const ClockParams& clock, bool autoStart) {
  SettingsResult result;
  result.overlay = overlay;
  result.crosshair = crosshair;
  result.clock = clock;
  result.autoStart = autoStart;

  DialogState st{overlay, crosshair, clock, autoStart, &result, parent};

  static const wchar_t* kCls = L"MotionSicknessSettingsDlg";
  static bool registered = false;
  if (!registered) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = &DlgProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kCls;
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);
    registered = true;
  }

  RECT rc; GetWindowRect(parent, &rc);
  int x = rc.left + 50, y = rc.top + 50;
  HWND h = CreateWindowExW(WS_EX_DLGMODALFRAME, kCls, L"设置",
      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
      x, y, 386, 500, parent, nullptr,
      GetModuleHandleW(nullptr), &st);
  if (!h) return result;

  EnableWindow(parent, FALSE);
  ShowWindow(h, SW_SHOW);
  UpdateWindow(h);

  MSG msg;
  while (!st.done) {
    if (GetMessage(&msg, nullptr, 0, 0) <= 0) break;
    if (IsDialogMessageW(h, &msg)) continue;
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  return result;
}
