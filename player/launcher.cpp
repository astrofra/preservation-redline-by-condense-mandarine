// SPDX-License-Identifier: GPL-3.0-or-later
#include "redline.h"
#include "launcher.h"
#include <windows.h>
#include <commctrl.h>
#include <string>

namespace {
HWND dialog;
bool ready;

void log_line(const wchar_t *text) {
    HWND list = GetDlgItem(dialog, IDC_LOG);
    auto index = SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    if (index >= 0) SendMessageW(list, LB_SETTOPINDEX, index, 0);
    UpdateWindow(list);
}

INT_PTR CALLBACK command(HWND hwnd, UINT msg, WPARAM key, LPARAM) {
    if (msg == WM_CLOSE || (msg == WM_COMMAND && LOWORD(key) == IDCANCEL)) {
        close_setup();
        return TRUE;
    }
    if (msg == WM_COMMAND && LOWORD(key) == IDC_START) {
        ready = true;
        EnableWindow(GetDlgItem(hwnd, IDC_START), FALSE);
        EnableWindow(GetDlgItem(hwnd, IDC_FULL_SCREEN), FALSE);
        return TRUE;
    }
    return FALSE;
}
} // namespace

bool setup(bool& fullscreen) {
    INITCOMMONCONTROLSEX init{sizeof init, ICC_PROGRESS_CLASS};
    if (!InitCommonControlsEx(&init)) return false;
    auto app = GetModuleHandleW(nullptr);
    dialog = CreateDialogW(app, MAKEINTRESOURCEW(IDD_SETUP), nullptr, command);
    if (!dialog) return false;
    auto icon = LoadIconW(app, MAKEINTRESOURCEW(IDI_REDLINE));
    SendMessageW(dialog, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
    CheckDlgButton(dialog, IDC_FULL_SCREEN, fullscreen ? BST_CHECKED : BST_UNCHECKED);
    log_line(L"Red Line by Condense & Mandarine  |  Equinoxe 2003");
    log_line(L"jfyeNG OpenGL  |  Windows reconstruction");
    log_line(L"Space to pause, S to save a frame, Esc to exit.");
    ShowWindow(dialog, SW_SHOW);
    SetFocus(GetDlgItem(dialog, IDC_START));
    MSG msg{};
    while (dialog && !ready && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(dialog, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (!ready) return false;
    fullscreen = IsDlgButtonChecked(dialog, IDC_FULL_SCREEN) == BST_CHECKED;
    return true;
}

void loading(const char *scene, unsigned index, unsigned count) {
    if (!dialog) return;
    std::wstring name = L"Loading  ";
    while (*scene) name.push_back(*scene++);
    log_line(name.c_str());
    SendDlgItemMessageW(dialog, IDC_PROGRESS, PBM_SETPOS, 100 * (index + 1) / count, 0);
    UpdateWindow(GetDlgItem(dialog, IDC_PROGRESS));
}

void close_setup() {
    if (dialog) DestroyWindow(dialog);
    dialog = nullptr;
}
