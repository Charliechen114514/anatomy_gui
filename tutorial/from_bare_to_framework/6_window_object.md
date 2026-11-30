---
title: 第 6 站 · 给窗口找个家
---

# 第 6 站 · 给窗口找个家

您在收官站把五处别扭数清了，练习也做了，代码的最后一次落脚点是 `src/tutorial/from_bare_to_framework/5_wrap_up/`。后半程咱们从本站开始，一处别扭对应一个站的安排，头一个被治的是第一处：状态全是全局变量。参考实现躺在仓库的 `src/tutorial/from_bare_to_framework/6_window_object/` 里，咱们把它留作对照：您照着本篇自己写，写完了再看它。

代码的分家从本站开始：一个站不再是一个 main.cpp，`app\demo.cpp` 住的是应用，`platform\window.h` 和 `platform\window.cpp` 住的是跟 Windows 打交道的那一层，往后的每一站都带着 `platform\` 走，第 7 站还会再添一个叫 `framework\` 的目录。入口顺手换成了 `wWinMain`（宽字符参数的版本）。练习里加的清空按钮收进了抽屉，第 11 站咱们要拿它去实测“框架里加一个控件要花多少”，到时候咱们再把它请出来。本站的 demo 回到三样控件的原型，跟第 4 站的版本是一一对应的。

## 五个全局变量，没有一行代码说得清主人是谁

第 4 站收工的时候，咱们把状态记在了文件头的五个全局变量里：

```cpp
namespace {
HWND g_edit_hwnd   = nullptr;
HWND g_button_hwnd = nullptr;
HWND g_label_hwnd  = nullptr;

wchar_t g_drawn_text[256] = L"（这行字是本程序自己画的，还没被更新过）";
RECT    g_drawn_rect{};
}
```

您数一遍就知道：三个是控件的 HWND，第四个装那行字的文本，第五个存它占的矩形（练习的清空按钮还会让第六个跟着进名单）。窗口自己的 HWND 不在里面，它一直只是 `WinMain` 里的一个局部变量，窗口过程靠参数把它接了回去。

五个变量的主人都是同一个窗口，可语言层面找不到一处写着归属的地方。您把 demo 复制一份、改个类名当第二个窗口用，两个窗口就抢了同一组变量：您在新窗口里敲一个字，旧窗口的 STATIC 也跟着变。拖动新窗口的边缘，旧窗口那边的编辑框也跟着挪。窗口销毁了以后，这几个变量还活着并指着一个已经死掉的 HWND，系统的任何一处机制都不会拦您。更麻烦的一处落在消息处理上：系统调 `WndProc` 的时候手里只有一个 `hwnd`，签名里没有留给对象的位置，而函数本身也认不出自己是谁，想碰 `g_edit_hwnd` 就只能去翻文件头上的全局变量。

窗口和它的状态之间需要一条语言级别的线，您不用再靠命名约定去维持它。线接上了以后，消息处理才找得回自己的位置。

## 把 this 挂到窗口自己身上

您改不了窗口过程的签名，系统的要求就写在 C 回调的类型里：

```cpp
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
```

系统调它的时候只知道 `hwnd`，别的都在它的视野之外。消息处理想写成的却是成员函数，让您伸手就能摸到自己的 `edit_` 和 `button_`。接上两边的，是系统给每个窗口留的指针大小槽位 `GWLP_USERDATA`，它专门给应用挂自己的数据。放指针的时机只有一个：`WM_NCCREATE` 到来的时候。您顺着窗口的创建顺序看一遍，理由自然就出来了——它在 `CreateWindowExW` 返回之前就发出来了，那时候窗口对象已经存在了，而 `create()` 还没返回，您正好有机会在里面做初始化。它又是第一条带着创建参数的消息，那些参数就是 `CreateWindowExW` 的最后一个实参。

于是创建窗口的时候，咱们把 `this` 从最后一个实参递了进去：

```cpp
    // The last argument is the only channel that reaches the window procedure
    // before CreateWindowExW returns, so the object travels through it.
    HWND hwnd = CreateWindowExW(0, kWindowClassName, title, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                 CW_USEDEFAULT, CW_USEDEFAULT, width, height, nullptr, nullptr,
                                 instance, this);
```

您看，接住它的是窗口过程里的这段代码：

```cpp
LRESULT CALLBACK Window::window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    // WM_NCCREATE is the only message that carries the creation parameters, and
    // it arrives before CreateWindowExW returns. Stash the object pointer here;
    // every later message reads it back.
    if (msg == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lparam);
        auto* self   = static_cast<Window*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
        return self->handle_message(msg, wparam, lparam);
    }

    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self != nullptr) {
        return self->handle_message(msg, wparam, lparam);
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}
```

`lpCreateParams` 是把 `this` 递进创建流程的入口（它住在 `CREATESTRUCTW` 这个装着创建参数的结构里），`WM_NCCREATE` 是唯一赶在窗口成型之前接住它的时机，之后的消息全靠 `GWLP_USERDATA` 把它取回来。您在调试器里断在 `window_proc` 的入口处，会看到第一次进来时 `GetWindowLongPtrW` 拿到的是空指针，`self->hwnd_ = hwnd` 那一行执行完了，值就变成了 `this`。

> `window_proc` 为什么必须是 `static`：普通成员函数身上藏着的 `this` 参数，签名跟系统要的函数指针对不上，您在 `lpfnWndProc` 那一行就会看到编译失败。而 `static` 成员函数身上没有隐藏参数，签名才是干净的。代价是它得自己想办法找回自己的 `this`，上面那段代码干的就是这件事。

> `SetWindowLongPtrW` 里的 `Ptr` 是认真的：您要是换成 `SetWindowLongW`，64 位下指针的高 32 位会被削掉，编译这一关还是过得去的，运行到第一次点击就是一条 0xC0000005 的访问冲突。

有了 `self`，您手里的消息处理就变成了一次虚函数调用：

```cpp
LRESULT Window::handle_message(UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd_, msg, wparam, lparam);
    }
}
```

子类覆写了 `handle_message`，就插进了消息流。框架二字在这一层没有更深的含义，无非是把系统定死的 C 回调，变成一件您能继承的东西。这一层的框架代码里还有两处值得看一眼：注册窗口类那步把“类已经注册过”当成功处理（第二个窗口是支持的用例，正好接住上面两个窗口的想象）。背景刷那个字段干脆给了空值，反正第 4 站的那句 `WM_ERASEBKGND` 返回 1 一直挡着它。

## demo 变成子类，行数从 248 涨到 375

咱们在应用侧能看到两处改动。demo 原来靠的是五个全局变量加一堆自由函数，现在缩成了一段声明，五个名字都收了进来（`kTextCapacity` 还是那个 256 的容量常量，声明在类的上面）：

```cpp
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
```

另一处的改动落在 `wWinMain` 的入口段，您一眼就能看到，原来那串注册窗口类、创建窗口、建控件、显示的动作，收成了几行：

```cpp
DemoWindow window;
if (!window.create(hInstance, L"From Bare to Framework · 6", 720, 480)) {
    return 1;
}
window.create_controls(hInstance);
window.show(nShowCmd);
```

您跑起来看到的东西跟第 4 站一样，还是三个控件、同样的布局、同样那行不会更新的字。状态有了主，而主是语言层面给的，而不是一个约定。消息循环咱们还留在应用里，它一共就是十五行上下的样子，是整个文件里最清楚的一段。

行数摆出来是这样的，您把四个数字放在一起看：

| | 行数 |
|:---|--:|
| 第 4 站的裸版（`main.cpp`） | 248 |
| 框架版 demo（`app\demo.cpp`） | 222 |
| 框架那层（`platform\window.h` + `.cpp`） | 153 |
| **框架版合计** | **375** |

代码从 248 行涨到了 375 行，多了 127 行，涨了一半。您在应用侧确实短了 26 行，注册窗口类、创建窗口那些一次性动作搬进了框架。框架那 153 行是新增的，其中 45 行上下是 doxygen 注释（仓库的写法要求把公开函数的参数和返回值写全），15 行上下花在 `this` 的搬运上，其余的留给接口和默认实现。

变长的行数，咱们不打算省掉。往后咱们还要把控件树、事件路由、布局、属性这一串东西放进这套框架，每过一层您都会看到，框架替您腾出来的地方派上了用场，而少了 `Window` 当宿主，那些东西就只好继续散回全局函数和全局变量的老样子。

状态收进了对象，可 `create_controls` 里还是一样的写法，三个 `CreateWindowExW` 的调用配上三个 ID 常量（ID 常量还搬回了 demo 文件顶部，怎么放都还是三处）。`handle_message` 里的分支您也没动过，五个消息分支还是挤在同一个 `switch` 的老地方，位置还得靠手算的魔数摆，文字改了界面上的字也不会跟着更新。下一层接走的是控件树。

## 本站验收

1. 五个全局变量清了零：`app\demo.cpp` 里 `g_` 开头的名字一个都找不到了，别扭清单第一处收官。
2. 窗口的行为跟第 4 站一致：三样控件、缩放重排、缩放不闪、DPI 不错位，自画那行照旧不更新（剩下的四处别扭原样活着）。
3. 两个窗口的想象实验成真：您在 `wWinMain` 里再声明一个 `DemoWindow`、再调一次 `create`，两个窗口各管各的状态，互不串门。

## 下一站

状态有了家，加一个控件要动的地方却还是三处（ID 常量、创建调用、分支判断），隔着几十行的距离彼此不认识。下一站咱们让控件成为一棵树、把三处收拢成一处：加一个控件的事，缩成了一行。咱们到 [让控件成为一棵树](7_widget_tree.md) 里见。
