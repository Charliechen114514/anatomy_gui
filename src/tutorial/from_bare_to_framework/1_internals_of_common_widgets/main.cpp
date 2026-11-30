#include <windows.h>
#include <winuser.h>

#include "widget_id.h"

namespace {
HWND g_edit_hwnd   = nullptr;
HWND g_button_hwnd = nullptr;
HWND g_label_hwnd  = nullptr;
}  // namespace


namespace {
// NOLINTBEGIN(readability-identifier-naming)
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // NOLINTEND(readability-identifier-naming)
    switch (msg) {
    case WM_COMMAND:
        // A control notified its parent. The envelope carries three things:
        //   LOWORD(wParam) = control ID, HIWORD(wParam) = notification code,
        //   lParam = the control's own HWND.
        if (LOWORD(wParam) == widget_id::kIdButton && HIWORD(wParam) == BN_CLICKED) {
            wchar_t text[256];
            GetWindowText(g_edit_hwnd, text, static_cast<int>(sizeof(text) / sizeof(text[0])));

            // A system-drawn STATIC: SetWindowText marks the control dirty
            // by itself, so the new text shows up with no extra step here.
            SetWindowText(g_label_hwnd, text);
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);  // Quit the Loop
        return 0;
    default:
        break;  // Do not process here, all go DefProc
    }

    // Windows Internaly handle the sessions
    return DefWindowProc(hwnd, msg, wParam, lParam);
}
}  // namespace


int WINAPI WinMain(HINSTANCE h_instance [[maybe_unused]],
                   HINSTANCE h_prev_instance [[maybe_unused]], LPSTR lp_cmd_line [[maybe_unused]],
                   int n_show_cmd [[maybe_unused]]) {
    // The class name ties registration to creation: one string, two call
    // sites, so it lives in a constant.
    constexpr wchar_t kClassName[] = L"BareCheckpoint1";

    WNDCLASSEXW internal_window_class{};
    internal_window_class.cbSize        = sizeof(WNDCLASSEXW);
    internal_window_class.lpfnWndProc   = WndProc;
    internal_window_class.hInstance     = h_instance;
    internal_window_class.lpszClassName = kClassName;
    internal_window_class.hCursor       = LoadCursor(nullptr, IDC_ARROW);

    // NOLINTBEGIN(performance-no-int-to-ptr)
    internal_window_class.hbrBackground =
        reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_WINDOW + 1));
    // NOLINTEND(performance-no-int-to-ptr)

    if (RegisterClassExW(&internal_window_class) == 0) {
        return 1;
    }

    HWND hwnd = CreateWindowEx(0, kClassName, L"From Bare to Framework · 0", WS_OVERLAPPEDWINDOW,
                               CW_USEDEFAULT, CW_USEDEFAULT, 720, 480, nullptr, nullptr, h_instance,
                               nullptr);

    if (hwnd == nullptr) {
        return 1;
    }

    // Create the Fonts here
    // Controls are windows too: same CreateWindowEx, the system's
    // pre-registered classes (EDIT / BUTTON / STATIC), a parent, and a
    // control ID smuggled through the hMenu parameter. Child coordinates
    // are relative to the parent's client area, in pixels, and they never
    // move on their own (fuel for pain point 4 - the next station replaces
    // these magic numbers with WM_SIZE).
    g_edit_hwnd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                  WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 20, 20, 680, 28, hwnd,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdEdit)),
                                  h_instance, nullptr);

    g_button_hwnd = CreateWindowEx(
        0, L"BUTTON", L"显示", WS_CHILD | WS_VISIBLE, 20, 56, 120, 36, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdButton)), h_instance, nullptr);

    g_label_hwnd = CreateWindowEx(
        0, L"STATIC", L"（系统画的 STATIC：会自己更新）", WS_CHILD | WS_VISIBLE, 20, 100, 680, 32,
        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdLabel)), h_instance,
        nullptr);

    // Controls default to the antique SYSTEM_FONT - small and cramped for
    // Chinese text. One WM_SETFONT each fixes it. Stock objects are shared;
    // never delete them.
    const auto* gui_font = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    SendMessage(g_edit_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
    SendMessage(g_button_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
    SendMessage(g_label_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);


    ShowWindow(hwnd, n_show_cmd);

    MSG msg{};
    while (true) {
        const BOOL kResult = GetMessage(&msg, nullptr, 0, 0);
        if (kResult == 0) {
            break;  // WM_QUIT
        }
        if (kResult == -1) {
            return 1;  // failure
        }

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}
