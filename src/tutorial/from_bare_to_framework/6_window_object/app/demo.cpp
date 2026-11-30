#include "platform/window.h"

namespace {

// Control IDs. Pain point 2 is untouched: each control still costs an ID
// constant, a CreateWindowExW call and a branch in the message handler.
constexpr int kIdEdit   = 1001;
constexpr int kIdButton = 1002;
constexpr int kIdLabel  = 1003;

constexpr int kTextCapacity = 256;

// The same demo as the concrete pass, now a Window subclass. Every global
// becomes a member and the message switch becomes a method: pain point 1 is
// gone, the other four are untouched on purpose.
class DemoWindow : public Window {
public:
    void create_controls(HINSTANCE instance);

protected:
    LRESULT handle_message(UINT msg, WPARAM wparam, LPARAM lparam) override;

private:
    void layout_controls();
    void on_button_clicked();
    void paint();

    HWND edit_   = nullptr;
    HWND button_ = nullptr;
    HWND label_  = nullptr;

    // The line the program paints itself, plus the rectangle it lives in. Both
    // used to be file-scope globals.
    wchar_t drawn_text_[kTextCapacity] = L"（这行字是本程序自己画的，还没被更新过）";
    RECT    drawn_rect_{};
};

}  // namespace

void DemoWindow::create_controls(HINSTANCE instance) {
    // NOLINTBEGIN(performance-no-int-to-ptr)
    edit_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 0, 0,
        handle(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdEdit)), instance, nullptr);

    button_ = CreateWindowExW(0, L"BUTTON", L"显示", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, handle(),
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdButton)), instance,
                              nullptr);

    label_ = CreateWindowExW(
        0, L"STATIC", L"（系统画的 STATIC：会自己更新）", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0,
        handle(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdLabel)), instance, nullptr);
    // NOLINTEND(performance-no-int-to-ptr)

    // Controls default to the antique SYSTEM_FONT, which renders Chinese small
    // and cramped. Stock objects are shared: never delete them.
    const auto* gui_font = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    SendMessageW(edit_, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
    SendMessageW(button_, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
    SendMessageW(label_, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);

    layout_controls();
}

void DemoWindow::layout_controls() {
    // The first WM_SIZE arrives from CreateWindowExW, before the children
    // exist. The guard is load-bearing.
    if (edit_ == nullptr) {
        return;
    }

    RECT client{};
    GetClientRect(handle(), &client);

    const int kMargin       = 20;
    const int kGap          = 8;
    const int kEditHeight   = 28;
    const int kButtonHeight = 36;
    const int kButtonWidth  = 120;
    const int kLabelHeight  = 32;
    const int kDrawnHeight  = 32;

    const int kContentWidth = client.right - client.left - (kMargin * 2);
    const int kEditTop      = kMargin;
    const int kButtonTop    = kEditTop + kEditHeight + kGap;
    const int kLabelTop     = kButtonTop + kButtonHeight + kGap;
    const int kDrawnTop     = kLabelTop + kLabelHeight + kGap;

    SetWindowPos(edit_, nullptr, kMargin, kEditTop, kContentWidth, kEditHeight,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(button_, nullptr, kMargin, kButtonTop, kButtonWidth, kButtonHeight,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(label_, nullptr, kMargin, kLabelTop, kContentWidth, kLabelHeight,
                 SWP_NOZORDER | SWP_NOACTIVATE);

    drawn_rect_.left   = kMargin;
    drawn_rect_.top    = kDrawnTop;
    drawn_rect_.right  = kMargin + kContentWidth;
    drawn_rect_.bottom = kDrawnTop + kDrawnHeight;
}

void DemoWindow::on_button_clicked() {
    wchar_t text[kTextCapacity];
    GetWindowTextW(edit_, text, kTextCapacity);

    // Output 1: a system-drawn STATIC. SetWindowTextW invalidates the control
    // itself, so the new text appears with no help from here.
    SetWindowTextW(label_, text);

    // Output 2: the line painted by paint(). Copy the text and stop: still no
    // InvalidateRect. Pain point 5 stays in place on purpose.
    lstrcpynW(drawn_text_, text, kTextCapacity);
}

void DemoWindow::paint() {
    PAINTSTRUCT paint_state{};
    HDC         window_dc = BeginPaint(handle(), &paint_state);

    // Compose the frame off screen and blit it in one go; painting straight
    // into the window DC leaves a visible gap between the two steps.
    RECT client{};
    GetClientRect(handle(), &client);
    HDC     buffer_dc = CreateCompatibleDC(window_dc);
    HBITMAP buffer    = CreateCompatibleBitmap(window_dc, client.right, client.bottom);
    HGDIOBJ previous  = SelectObject(buffer_dc, buffer);

    // WM_ERASEBKGND refuses to erase, so the frame starts here.
    // NOLINTBEGIN(performance-no-int-to-ptr)
    FillRect(buffer_dc, &client, reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_WINDOW + 1)));
    // NOLINTEND(performance-no-int-to-ptr)

    SetBkMode(buffer_dc, TRANSPARENT);
    DrawTextW(buffer_dc, drawn_text_, -1, &drawn_rect_,
              DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);

    BitBlt(window_dc, 0, 0, client.right, client.bottom, buffer_dc, 0, 0, SRCCOPY);

    SelectObject(buffer_dc, previous);
    DeleteObject(buffer);
    DeleteDC(buffer_dc);

    EndPaint(handle(), &paint_state);
}

LRESULT DemoWindow::handle_message(UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_COMMAND:
        // LOWORD(wparam) is the control ID, HIWORD(wparam) the notification
        // code, lparam the control's own HWND.
        if (LOWORD(wparam) == kIdButton && HIWORD(wparam) == BN_CLICKED) {
            on_button_clicked();
            return 0;
        }
        break;

    case WM_SIZE:
        // Nothing else moves the controls. layout_controls reads the fresh
        // client size straight from the window.
        if (wparam != SIZE_MINIMIZED) {
            layout_controls();
        }
        return 0;

    case WM_ERASEBKGND:
        // Claim the erase and do nothing: paint() owns the whole client area.
        return 1;

    case WM_PAINT:
        paint();
        return 0;

    case WM_DPICHANGED: {
        // Windows suggests a new rectangle and expects SetWindowPos back. The
        // WM_SIZE that follows re-runs layout_controls.
        // NOLINTBEGIN(performance-no-int-to-ptr)
        const auto* suggested = reinterpret_cast<const RECT*>(lparam);
        // NOLINTEND(performance-no-int-to-ptr)
        SetWindowPos(handle(), nullptr, suggested->left, suggested->top,
                     suggested->right - suggested->left, suggested->bottom - suggested->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }

    default:
        break;
    }

    // Everything else, WM_DESTROY included, belongs to the base class.
    return Window::handle_message(msg, wparam, lparam);
}

// Naming exemption: the parameter names follow the winbase.h declaration and
// MSDN.
// NOLINTBEGIN(readability-identifier-naming)
int WINAPI wWinMain(HINSTANCE hInstance, [[maybe_unused]] HINSTANCE hPrevInstance,
                    [[maybe_unused]] PWSTR pCmdLine, int nShowCmd) {
    // NOLINTEND(readability-identifier-naming)
    DemoWindow window;
    if (!window.create(hInstance, L"From Bare to Framework · 6", 720, 480)) {
        return 1;
    }
    window.create_controls(hInstance);
    window.show(nShowCmd);

    // The message loop stays in the application: it is fifteen lines and it is
    // the clearest thing in the file.
    MSG msg{};
    while (true) {
        const BOOL kResult = GetMessageW(&msg, nullptr, 0, 0);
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
