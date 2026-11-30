---
title: 第 1 站 · 控件也是窗口
---

# 第 1 站 · 控件也是窗口

您从第 0 站拿到了一个站得住的空窗口，那一版的代码住在 `src/tutorial/from_bare_to_framework/0_start_from_baremetal/` 里。这一篇咱们往窗口里加三样东西：一个能打字的输入框，一个能点的按钮，一行会跟着变的字。加完之后的代码也在仓库里：`src/tutorial/from_bare_to_framework/1_internals_of_common_widgets/`，新加的文件有两份：`main.cpp` 和 `widget_id.h`，编出来的 exe 叫 `bare_1_internals_of_common_widgets`。咱们按相对第 0 站新加了什么来读，您想自己敲一遍的话，对着本篇的代码块拼就是。

有个细节您别奇怪：第 1 站的窗口标题还写着 From Bare to Framework · 0，敲代码的人没顾上改，您改不改都行，咱们只看功能。

## 控件用的还是同一个 CreateWindowEx

咱们说控件也是窗口，是因为用的还是同一个 `CreateWindowEx`，要改的只是父窗口和样式位。第 1 站创建输入框的代码是这样的：

```cpp
g_edit_hwnd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                              WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 20, 20, 680, 28, hwnd,
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdEdit)),
                              h_instance, nullptr);
```

系统早就注册好了 `EDIT`、`BUTTON`、`STATIC` 这些窗口类，您不用再碰 `RegisterClassExW`。父窗口就是咱们第 0 站开出来的那个 `hwnd`，样式位 `WS_CHILD` 声明的是子窗口的身份，`WS_VISIBLE` 让它生下来就是可见的，`WS_EX_CLIENTEDGE` 那一圈凹下去的边是扩展样式给的，`ES_AUTOHSCROLL` 让输入框里的长文字横向滚动。

按钮和标签走的同款路线，咱们换的只是类名、文字和尺寸：

```cpp
g_button_hwnd = CreateWindowEx(
    0, L"BUTTON", L"显示", WS_CHILD | WS_VISIBLE, 20, 56, 120, 36, hwnd,
    reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdButton)), h_instance, nullptr);

g_label_hwnd = CreateWindowEx(
    0, L"STATIC", L"（系统画的 STATIC：会自己更新）", WS_CHILD | WS_VISIBLE, 20, 100, 680, 32,
    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(widget_id::kIdLabel)), h_instance,
    nullptr);
```

咱们看参数，最别扭的一个是 `hMenu`：它的名字和类型都是给顶层窗口的菜单准备的，到了子窗口这里，塞进去的却是一个叫控件 ID 的整数。看着别扭的 `reinterpret_cast` 出自这里，而它是官方约定，SDK 自己也是这么写的。

坐标那几个数字值得咱们停一下。子窗口的坐标相对的是父窗口的客户区，坐标单位用的是像素，第 1 站代码的注释里把这两点都写了。您盯着看会发现它们不是随手写的：按钮的 y 是 56，正好是 20 加 28 加 8 的结果，三个数依次是左边距、输入框的高度、行与行的间距。标签的 y 是 100，又是一个 56 加 36 加 8 的结果。输入框和标签的宽是 680，是 720 减掉左右边距剩下的数。位置本来就是一套加法算出来的，只不过眼下加法是人做的，代码拿到的是答案。等窗口缩放了，答案也就过时了，把加法搬进代码的活，是第 2 站的正题。

三个 HWND 存进了文件顶上那排全局变量，要用的人随手就够得着。这样图方便是有代价的，咱们到第 5 站再算它。

## WM_COMMAND 送来的是个信封

您把按钮点下去，程序收到的是一条 `WM_COMMAND`。它送来的是个信封，里面装着的三样东西分别管一件事：`LOWORD(wParam)` 给的是控件 ID，`HIWORD(wParam)` 给的是通知码（按钮被按下那一下的码是 `BN_CLICKED`），`lParam` 递过来的是控件自己的 HWND。三样凑齐了，您才能确定是谁在报什么。第 1 站处理它的分支是这样的：

```cpp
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
```

判断凑齐了 ID 和通知码才动手：把输入框里的字读出来、写给标签。`GetWindowText` 的第三个参数要的是字符数不是字节数，所以代码里才有 `sizeof(text) / sizeof(text[0])` 那一截换算。分支末尾用的是 `break` 而不是 `return`：命令不是自己的就往下走，出了 `switch` 由函数末尾那句 `DefWindowProc` 接住。您那个 `WndProc` 的 `default` 分支 `break` 出来，走的也是同一句。

有一个值得您看在眼里的对照：`SetWindowText` 一句就把标签换好了，重画的事谁都没管，它内部自己把控件标成了脏（系统给每个窗口记着一份哪儿该重画的清单，标了脏就等于往清单上添了名字），剩下的交给系统。咱们自己画东西的时候没有这个待遇，第 4 站咱们会拿它当反面参照。

## 字体不打补丁，中文又小又挤

控件默认带的是古董字体，里头的中文又小又挤。咱们下的补丁是三行 `WM_SETFONT`：

```cpp
const auto* gui_font = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
SendMessage(g_edit_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
SendMessage(g_button_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
SendMessage(g_label_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gui_font), TRUE);
```

`GetStockObject` 领到的是共享对象（库存里现成的一份），删了会出事，因为系统手里握着的也是同一份，您根本删不动它。`SendMessage` 的最后一个参数传 `TRUE`，拿到新字体的控件会自己重画一遍。

## 加一个控件要动三个地方

往后您想加第四个控件（比如加一个清空用的按钮），要动的地方是三处：

1. `widget_id.h` 里添一个新的 ID 常量，`kIdEdit`、`kIdButton`、`kIdLabel` 那排要多出一行。
2. `WinMain` 里添一次同款的 `CreateWindowEx`。
3. `WndProc` 的 `WM_COMMAND` 里添一个判断分支。

ID 常量单独住了 `widget_id.h`，咱们把它包在了 `widget_id` 命名空间里，整个文件的内容是这样的：

```cpp
#pragma once

namespace widget_id {
constexpr int kIdEdit   = 1001;
constexpr int kIdButton = 1002;
constexpr int kIdLabel  = 1003;
}  // namespace widget_id
```

`main.cpp` 顶部多了一行 `#include "widget_id.h"` 把它们引进来，咱们用的时候带着 `widget_id` 的前缀，名字就好认了。改的地方隔着两个文件几十行，漏掉一处的后果是编译照样通过，只是您手上会多出一个点了没反应的按钮。咱们到第 5 站数别扭的时候，它就排第二了。

## 本站验收

1. 窗口里有输入框、按钮、一行文本，能点、能打字。
2. 点一下按钮，标签上的字换成输入框里的内容。
3. 中文显示正常：三行 `WM_SETFONT` 拿掉哪一行，哪个控件就退回又小又挤的古董字体。

## 下一站

拖住窗口的右下角往里缩：输入框的右边不动，多出来的地方全是空白。再往小了拖，输入框就被裁掉了。控件停在被创建时的位置上，不动了，位置是写死的数字，窗口变了它不跟着变。下一站咱们把加法搬进代码、让每一样东西跟着窗口跑：[位置是算出来的](2_computed_positions.md)。
