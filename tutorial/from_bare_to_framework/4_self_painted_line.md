---
title: 第 4 站 · 自己画的那一行
---

# 第 4 站 · 自己画的那一行

您在第 3 站把 DPI 的另一半接住了，代码住的地方是 `src/tutorial/from_bare_to_framework/3_dpi_and_manifest/`。咱们在动手加东西之前，把屏幕上的像素归个属：系统控件的像素有人替咱们画，按钮和输入框画在系统的窗口过程里（`BUTTON`、`EDIT` 这些系统类注册在 user32 一侧），把各窗口的画面拼上屏的那一步归 DWM。DWM 的全名是桌面窗口管理器，是系统里替所有窗口拼画面的组件。本站咱们往这个分工里插一手：自己画的第四行内容。流程跟上一站是一样的：您从第 3 站的代码自己往上加，换掉类名和标题的编号，参考实现躺在仓库的 `src/tutorial/from_bare_to_framework/4_self_painted_line/` 里，加完了再对照。

## 自画内容的家：一个字符串加一块矩形

系统控件的像素有人替咱们画，咱们自己画的字没有这个待遇，状态得自己找地方放。要加的是两个新的全局变量：

```cpp
// The line this program paints itself, plus the rectangle layout_controls
// hands it. More file-scope state, same debt as the HWNDs above (fuel for
// pain point 1).
static wchar_t g_drawn_text[256] = L"（这行字是本程序自己画的，还没被更新过）";
static RECT    g_drawn_rect{};
```

`g_drawn_text` 存着要画的字，`g_drawn_rect` 存的是画在哪。又是两个新的全局变量，别扭清单的第一处又添了两票。`g_drawn_rect` 的值要由布局函数给，咱们在 `layout_controls` 里要添上这么一段：

```cpp
    const int kDrawnHeight = 32;
    const int kDrawnTop    = kLabelTop + kLabelHeight + kGap;
```

您把它加在算 `kLabelTop` 的那一排下面，再往函数的结尾添上这么几句：

```cpp
    // The painted line is not a window, so it gets no SetWindowPos: its
    // rectangle is arithmetic handed to WM_PAINT through a global.
    g_drawn_rect.left   = kMargin;
    g_drawn_rect.top    = kDrawnTop;
    g_drawn_rect.right  = kMargin + kContentWidth;
    g_drawn_rect.bottom = kDrawnTop + kDrawnHeight;
```

画的那行字不是窗口，它的位置没人用 `SetWindowPos` 去设，矩形是布局算出来、塞进全局、`WM_PAINT` 再取用的。这是全局变量的另一宗用法：控件的位置存在系统里，自画内容的位置咱们得自己存。

## WM_PAINT：整帧在内存里拼好

咱们画画的入口是一条 `WM_PAINT` 消息，处理的分支是这一段（添进 `WndProc` 的 `switch`，放在 `WM_SIZE` 的后面就行）：

```cpp
case WM_PAINT: {
    PAINTSTRUCT paint{};
    HDC         window_dc = BeginPaint(hwnd, &paint);

    // Double buffer: compose the frame in an off-screen bitmap, then blit
    // it in one go. Painting straight into the window DC leaves a visible
    // gap between filling the background and drawing the text.
    RECT client{};
    GetClientRect(hwnd, &client);
    HDC     buffer_dc = CreateCompatibleDC(window_dc);
    HBITMAP buffer    = CreateCompatibleBitmap(window_dc, client.right, client.bottom);
    HGDIOBJ previous  = SelectObject(buffer_dc, buffer);

    // WM_ERASEBKGND below refused to erase, so the frame starts here.
    // NOLINTBEGIN(performance-no-int-to-ptr)
    FillRect(buffer_dc, &client,
             reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_WINDOW + 1)));
    // NOLINTEND(performance-no-int-to-ptr)

    // The line this program paints itself. The STATIC above refreshes on
    // its own; this one changes only when something asks for an
    // invalidate (fuel for pain point 5).
    SetBkMode(buffer_dc, TRANSPARENT);
    DrawTextW(buffer_dc, g_drawn_text, -1, &g_drawn_rect,
              DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);

    BitBlt(window_dc, 0, 0, client.right, client.bottom, buffer_dc, 0, 0, SRCCOPY);

    SelectObject(buffer_dc, previous);
    DeleteObject(buffer);
    DeleteDC(buffer_dc);

    EndPaint(hwnd, &paint);
    return 0;
}
```

咱们认几个函数。`BeginPaint` 把画图用的设备上下文交到咱们手里（HDC 这名字指的就是一套能往表面上画图的画笔套餐），收尾还回去靠的是 `EndPaint`。中间那一段是双缓冲：`CreateCompatibleDC` 和 `CreateCompatibleBitmap` 在内存里造出一块和窗口一样大的画布，`SelectObject` 把画布装进了上下文。

直接往窗口 DC 上画的版本，会在背景擦掉和文字画上之间露出一个肉眼可见的缝隙，您缩放窗口的时候能看见它闪一下。双缓冲的思路是把整帧在内存画布里组好，再由 `BitBlt` 一次性地贴过去（`SRCCOPY` 说的是源覆盖目标的贴法），缝隙就没了。`FillRect` 往画布上刷的是背景，`DrawTextW` 负责把那行字画进算好的矩形，四个标志位管的是左对齐、单行、垂直居中、放不下的时候结尾补的是省略号。

收尾的三行咱们别漏掉：

- `SelectObject` 把旧位图换回去。
- `DeleteObject` 把画布的位图删掉。
- `DeleteDC` 把内存里的上下文还回去。

画图的资源您要是不还回去，攒下去吃的就是系统资源，本站验收的第三条，说的就是这几行。

## 拒绝系统擦背景

```cpp
case WM_ERASEBKGND:
    // Claim the erase and do nothing. The class brush set in WinMain
    // never runs now: WM_PAINT below owns the whole client area. Letting
    // the system erase first is what makes a resize flash.
    return 1;
```

返回 1 等于把擦背景的活揽下来不干：整个客户区已经归了 `WM_PAINT`，背景的填充在画布里由 `FillRect` 做过了。注册窗口类时给的那个背景刷从此不再跑，第 0 站交代过它的来历。系统跟着又擦了一遍，反而会多出一道闪烁，您拖窗口边框的时候画面不闪，功劳的一半要记在这个返回值上。

## 两个输出对不上

点击的处理那边也得添一行，第 1 站咱们预告过这个对照。在 `WM_COMMAND` 的分支里、`SetWindowText` 那行的下面加上：

```cpp
        // Output 2 - the line painted in WM_PAINT below. Copy the text and
        // stop: no InvalidateRect, on purpose. Nothing marks that
        // rectangle dirty, so the line keeps showing its previous value.
        // Pain point 5, left in place deliberately.
        lstrcpynW(g_drawn_text, text, 256);
```

然后您跑起来点一下按钮，屏幕上就是活生生的对照：

- 系统画的 `STATIC`，文字跟着变了。
- 程序自己画的那一行，纹丝不动。

`SetWindowText` 内部把控件标成了脏，剩下的重画交给系统，就是第 1 站看在眼里的那个待遇。`lstrcpynW` 只是把字符串拷进了全局变量，拷完就停手了，把 `g_drawn_rect` 标成脏的动作谁也没做。您想让文字跟着变的话，就由您自己补一句：

```cpp
InvalidateRect(hwnd, &g_drawn_rect, TRUE);
```

这一句咱们故意不补，它就是第五处别扭的活标本：数据换了、画面不知道，更新画面的事全靠人记得，留给咱们在第 5 站数。原生控件的像素不是您画的，一行绘制代码都没写的版本里按钮照样出现了，答案全在系统类的窗口过程上。

## 本站验收

1. 标签下面多了一行自画的字，开窗就是那句“（这行字是本程序自己画的，还没被更新过）”。
2. 缩放窗口不闪：整帧在内存里拼好，一次贴上去。
3. 画图的资源每帧都还干净：位图删了、上下文还了。
4. 改状态界面更新：点按钮，`STATIC` 跟着变。自己画的那行纹丝不动，您知道缺的那一句在哪，它留给第 5 站数数。

## 下一站

程序到这里就完整了：窗口站住了，控件能点能打字了，布局跟着缩放走了，DPI 也不错位了，连自画那行的脾气您也摸清了。下一站咱们不摞新的层，把攒下的五处别扭逐个指认，再把三个配套的练习一并交给您，它们摸的全是别扭的地方：[收官：五处别扭与三个练习](5_wrap_up.md)。
