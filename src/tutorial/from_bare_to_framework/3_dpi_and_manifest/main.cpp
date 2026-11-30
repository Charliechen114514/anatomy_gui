#include <windows.h>
#include <winuser.h>

#include "widget_id.h"

namespace {
HWND g_edit_hwnd   = nullptr;
HWND g_button_hwnd = nullptr;
HWND g_label_hwnd  = nullptr;

// Place the controls by hand. Every resize runs this, and every new control
// costs one more SetWindowPos plus more arithmetic (fuel for pain point 4).
// The margin lives here as a local constant and nothing else can read it.
//
// Ordering trap: the first WM_SIZE arrives from CreateWindowEx before the
// child windows exist, so the guard below is load-bearing - not defensive
// programming. Set a breakpoint on it and watch all three HWNDs read 0.
void layout_controls(HWND parent) {
    if (g_edit_hwnd == nullptr) {
        return;
    }

    RECT client{};
    GetClientRect(parent, &client);

    const int kMargin       = 20;
    const int kGap          = 8;
    const int kEditHeight   = 28;
    const int kButtonHeight = 36;
    const int kButtonWidth  = 120;
    const int kLabelHeight  = 32;

    const int kContentWidth = client.right - client.left - (kMargin * 2);
    const int kEditTop      = kMargin;
    const int kButtonTop    = kEditTop + kEditHeight + kGap;
    const int kLabelTop     = kButtonTop + kButtonHeight + kGap;

    SetWindowPos(g_edit_hwnd, nullptr, kMargin, kEditTop, kContentWidth, kEditHeight,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(g_button_hwnd, nullptr, kMargin, kButtonTop, kButtonWidth, kButtonHeight,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(g_label_hwnd, nullptr, kMargin, kLabelTop, kContentWidth, kLabelHeight,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}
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
    case WM_SIZE:
        // Nothing else moves the controls: they sit where layout_controls
        // last put them until this branch runs again (fuel for pain point
        // 4). Both 16-bit halves of lParam read 0 while minimized, so skip
        // that state instead of laying out a 0-wide row.
        if (wParam != SIZE_MINIMIZED) {
            layout_controls(hwnd);
        }
        return 0;
    case WM_DPICHANGED: {
        // The other half of the manifest's DPI declaration. Declaring
        // per-monitor awareness (app.manifest has been wired into the build
        // since station 0) means the system stops bitmap-stretching the
        // window and sends this message instead: it hands over a suggested
        // rectangle in lParam and expects one SetWindowPos back. The WM_SIZE
        // that follows re-runs layout_controls - the layout code itself
        // never learns about DPI.
        // NOLINTBEGIN(performance-no-int-to-ptr)
        const auto* suggested = reinterpret_cast<const RECT*>(lParam);
        // NOLINTEND(performance-no-int-to-ptr)
        SetWindowPos(hwnd, nullptr, suggested->left, suggested->top,
                     suggested->right - suggested->left, suggested->bottom - suggested->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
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
    constexpr wchar_t kClassName[] = L"BareCheckpoint3";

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

    // WS_CLIPCHILDREN: the parent's repaints stay off the rectangles the
    // controls occupy. Without it, resizing leaves ghosts behind the
    // controls - and resizing is exactly what station 2 made constant.
    HWND hwnd = CreateWindowEx(0, kClassName, L"From Bare to Framework · 3",
                               WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                               720, 480, nullptr, nullptr, h_instance, nullptr);

    if (hwnd == nullptr) {
        return 1;
    }

    // The zeros below are placeholders. The real geometry arrives from
    // layout_controls, which runs before ShowWindow, so nothing ever shows
    // at 0,0: the first WM_SIZE already fired during CreateWindowEx, while
    // the children did not exist, and layout_controls' guard swallowed it.
    g_edit_hwnd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                  WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdEdit)),
                                  h_instance, nullptr);

    g_button_hwnd = CreateWindowEx(
        0, L"BUTTON", L"显示", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdButton)), h_instance, nullptr);

    g_label_hwnd = CreateWindowEx(
        0, L"STATIC", L"（系统画的 STATIC：会自己更新）", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdLabel)), h_instance, nullptr);

    // Controls default to the antique SYSTEM_FONT - small and cramped for
    // Chinese text. One WM_SETFONT each fixes it. Stock objects are shared;
    // never delete them.
    const auto* gui_font = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    SendMessage(g_edit_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
    SendMessage(g_button_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
    SendMessage(g_label_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);

    // Place the controls once before the window appears.
    layout_controls(hwnd);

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
