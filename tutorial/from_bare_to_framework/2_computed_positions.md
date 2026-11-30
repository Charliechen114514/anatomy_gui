---
title: 第 2 站 · 位置是算出来的
---

# 第 2 站 · 位置是算出来的

您在第 1 站的窗口里已经有了输入框、按钮和一行会变的字，代码住的地方是 `src/tutorial/from_bare_to_framework/1_internals_of_common_widgets/`。三样东西的位置是写死的 20、56、100，加法是您在脑子里做的，代码拿到的是答案。您拖一下窗口的右下角就露馅了：控件停在了原地，右边的空白越来越大，拖小了输入框还被裁掉。本站咱们把加法搬进代码。参考实现已经躺在仓库的 `src/tutorial/from_bare_to_framework/2_computed_positions/` 里了，咱们加完了再看它：您从第 1 站的代码自己往上加，类名和标题的编号记得换新。

## 布局函数：把加法搬进代码

咱们要接的函数放在 `WndProc` 前面就行：

```cpp
// Place the controls by hand. Every resize runs this, and every new control
// costs one more SetWindowPos plus more arithmetic (fuel for pain point 4).
// The margin lives here as a local constant and nothing else can read it.
//
// Ordering trap: the first WM_SIZE arrives from CreateWindowEx before the
// child windows exist, so the guard below is load-bearing.
static void layout_controls(HWND parent) {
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
```

那排常量您应该认得，第 1 站手算用的 20、8、28、36 就是它们。三行 `Top` 是加式：`kButtonTop` 由输入框的顶、高度和间距加出来，`kLabelTop` 又是在它上面加出来的。宽度不再写死了，`GetClientRect` 拿到客户区的当前宽，减掉左右两边的边距，剩下的就是内容宽。`SetWindowPos` 的活是挪窗口，跟着的两个标志位交代附加行为：`SWP_NOZORDER` 说的是这次不碰层叠顺序，`SWP_NOACTIVATE` 说的是挪它不抢焦点。

创建参数那边咱们还有一处配套的改动：三个 `CreateWindowEx` 的坐标和尺寸全改成 0，占位用的：

```cpp
g_edit_hwnd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                              WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd,
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdEdit)),
                              h_instance, nullptr);
```

控件造出来是 0×0 的，靠什么上屏？咱们在 `ShowWindow` 之前手动调一次 `layout_controls`，把三样东西摆好了再亮相：

```cpp
    // Place the controls once before the window appears. The WM_SIZE that
    // arrived during creation fired while the children did not exist yet.
    layout_controls(hwnd);

    ShowWindow(hwnd, n_show_cmd);
```

您在代码里看到的几个 0 是占位符，真正的几何尺寸是布局函数给的。

第 1 站还留了一个值得回头看的变化：按钮的 HWND 本来可以不进全局，`WM_COMMAND` 的 `lParam` 里就有它。可布局函数一次要挪的控件有三个，它就得常驻了。第 5 站咱们数别扭的时候，第一条数的就是这排全局变量。

## WM_SIZE：窗口一变就重算

咱们往 `WndProc` 的 `switch` 里添一个分支：

```cpp
case WM_SIZE:
    // Nothing else moves the controls: they sit where they were put until
    // this branch runs again (fuel for pain point 4).
    if (wParam != SIZE_MINIMIZED) {
        layout_controls(hwnd);
    }
    return 0;
```

`WM_SIZE` 到达的时机是窗口尺寸变了。新尺寸就装在 `lParam` 里：低 16 位放的是宽，高 16 位放的是高。咱们没去拆它，`layout_controls` 自己调 `GetClientRect` 取到的是最新值，两处拿到的会是同一个数。窗口最小化的时候两个值都是 0，所以有 `SIZE_MINIMIZED` 的单独判断，不然布局算出来的宽度就成了 0。

第一条 `WM_SIZE` 的来历值得专门看：它不是您拖窗口拖出来的。窗口在 `CreateWindowEx` 内部被创建的过程中，系统已经把尺寸问过一遍了。那时候咱们的三个子窗口还没建出来，三个 HWND 的值还都是空指针，函数开头那句护栏把它拦下来了。您把断点停上去，监视窗口里三个 HWND 的值全是 0：函数开头那句 `if (g_edit_hwnd == nullptr)` 是这段代码真的会走到的分支，而不是防御性编程。

等您把这些都接好了，程序开场的故事是这样的：`CreateWindowEx` 开窗口的时候第一条 `WM_SIZE` 在半路上就被护栏拦下了，三个控件随后出生、领了字体，您在 `ShowWindow` 之前手动调的那次 `layout_controls` 把它们摆好，窗口亮相的时候就是摆好的样子。往后每一条 `WM_SIZE` 都来自您的拖动，布局也跟着重算了一遍。

## 父窗口样式里补一位：WS_CLIPCHILDREN

把 `WinMain` 里 `CreateWindowEx` 的样式参数改成 `WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN`。它的作用是让父窗口重画时避开子控件占的那块区域。少了它，您拖窗口边框的时候，子控件的身上会留下一层拖影。第 0 站咱们欠下的这个样式位，现在补它正合适：布局接管了位置之后，每一次缩放都是父窗口的大面积重画加控件搬家。

## 本站验收

1. 拖住窗口的右下角缩放：输入框的宽度跟着变，按钮和标签挪到新的位置上。
2. 窗口缩到很小再放大，布局不乱。最小化再恢复，也没事。
3. 起手新建的目录被 CMake 认了出来：构建完，`build/bin/` 下多了一个 `bare_2_computed_positions.exe`。

## 下一站

窗口的缩放现在自如了，控件也跟着走了。可您把它拖到一台缩放比例不同的显示器上，事情就不对了：窗口突然大出了一圈，位置也跟着错开了。病根出在构建里挂着的 manifest（随 exe 一起走的一份声明文件），它从第 0 站起就替您挡着两种病，也把一半的活儿推给了您自己。下一站咱们把两件事一起讲清楚：[糊和丑，还有声明之后的另一半](3_dpi_and_manifest.md)。
