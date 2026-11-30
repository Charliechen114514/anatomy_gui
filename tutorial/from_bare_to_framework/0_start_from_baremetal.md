---
title: 第 0 站 · 让窗口站住
---

# 第 0 站 · 让窗口站住

这是重走线的起点站。往后的每一篇，咱们都在上一站的代码上加东西，加满了六站，您手里就有了一个完整的裸 Win32 程序。起点的代码已经在仓库里：`src/tutorial/from_bare_to_framework/0_start_from_baremetal/main.cpp`，一个不带任何封装的空窗口。

工具链是跑在 Windows 上的 clang-cl 加 Ninja，装法看仓库根 CMakeLists.txt 开头的注释。咱们在仓库根上配置一次、构建一次：

```bash
cmake -G Ninja -B build -S .
cmake --build build -j
```

编出来的 exe 落在 `build/bin/bare_0_start_from_baremetal.exe`。您双击它，屏幕上出现一个 720×480 的窗口，标题上写的是 From Bare to Framework · 0，您可以拖动它、缩放它、关闭它。窗口里是空的：客户区（窗口里去掉标题栏和边框，真正归您用的那块地方）什么都没有。本站咱们只干一件事：让窗口站住。

## 入口函数不叫 main

Windows 程序的入口不是 `main`，这一点在构建目标被设成 WINDOWS 子系统的时候就定下来了。咱们把构建文件放在 `src/tutorial/from_bare_to_framework/CMakeLists.txt`，创建目标的写法是：

```cmake
add_executable(bare_${checkpoint} WIN32 ${sources} app.manifest)
```

`WIN32` 这个关键字告诉 CMake 的是：目标按窗口程序处理，链接器要找的入口就叫 `WinMain`。您要是按 C++ 的习惯写下了 `main`，它就被晾在一边了，链接器报回来的是一行 `error LNK2019: 无法解析的外部符号 WinMain`。

第 0 站的入口，您写下的就是下面这段：

```cpp
int WINAPI WinMain(HINSTANCE h_instance [[maybe_unused]],
                   HINSTANCE h_prev_instance [[maybe_unused]], LPSTR lp_cmd_line [[maybe_unused]],
                   int n_show_cmd [[maybe_unused]]) {
```

第一个参数 `h_instance` 是本模块在内存里的实例句柄（Windows 加载您的 exe 时发给它的一个编号，有了它，系统才知道说话的是哪个模块），注册窗口类和创建窗口都缺不了它。后面三个参数咱们眼下用不上，全部标了 `[[maybe_unused]]`，省下编译器的一串警告。

## 注册窗口类，五项都缺不了

窗口类要回答的是两个问题：窗口长什么样，消息送到谁的手里。消息就是系统塞给程序的一条条通知，鼠标动一下、键盘按一下、窗口该重画了，都是各自的一条。您在第 0 站填进 `WNDCLASSEXW` 结构体的字段是这些：

```cpp
constexpr wchar_t kClassName[] = L"BareCheckpoint0";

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
```

这五项咱们哪一项都缺不了：窗口过程（`lpfnWndProc`，消息的最终去处，讲它的段落就在下面）、类名（`lpszClassName`）、光标（`hCursor`，鼠标停进窗口时的样子）、背景刷（`hbrBackground`，擦背景用的刷子），外加一个报尺寸的 `cbSize`。

类名在进程内必须是唯一的，重名注册的结果是失败，`GetLastError()` 报回来的错误码是 1410。咱们给第 0 站起的名字是 `BareCheckpoint0`，往后每一站都换新的。

`reinterpret_cast` 那两行是 SDK 的官方写法而不是咱们偷懒：背景刷的来源是系统颜色索引，它的值是 `COLOR_* + 1`，而 `HBRUSH` 是个句柄类型，咱们得靠这个转换把整数塞进去。旁边那对 `NOLINT` 注释是在跟 clang-tidy 打招呼：这个转换是故意的，让它别再报了。

## 把窗口开出来

注册成功之后咱们要做的，就只剩给 `CreateWindowEx` 填参数了：

```cpp
HWND hwnd = CreateWindowEx(0, kClassName, L"From Bare to Framework · 0", WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT, 720, 480, nullptr, nullptr, h_instance,
                           nullptr);
```

注册和创建用的类名是同一个，所以咱们把它抽成了常量。样式位眼下只挂了 `WS_OVERLAPPEDWINDOW` 一个，标题栏、可拖的边框、最小化最大化按钮都是它给的。位置咱们交给 `CW_USEDEFAULT` 让系统挑，初始的大小是 720×480。到第 2 站做布局的时候，咱们还会在这里补一个 `WS_CLIPCHILDREN`，它挡的病到时候讲。

## 让消息转起来

窗口开出来了，咱们手上还缺一个让消息动起来的循环：

```cpp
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
```

`GetMessage` 给回来的 0 和 -1 是两件事：0 表示收到了 `WM_QUIT`，该退出了，-1 表示的是出错。把判断写成 `while (GetMessage(...))` 的版本，-1 会被当成继续的信号，错误就这么没了，而循环接着空转，任务管理器里您能看到一个挂着的进程。

`TranslateMessage` 的活是把按键消息翻成字符消息，`DispatchMessageW` 的活是把消息递给窗口过程。这个环一圈一圈地转下去，程序就活在咱们手里。

## 消息的最后去处

消息最后的去处是 `WndProc`，您在 `switch` 上一条条看下去，每个分支回答的都是一条消息。第 0 站的 `WndProc` 只认得一条：

```cpp
switch (msg) {
case WM_DESTROY:
    PostQuitMessage(0);  // Quit the Loop
    return 0;
default:
    // Windows Internaly handle the sessions
    return DefWindowProc(hwnd, msg, wParam, lParam);
}
```

`default` 分支那句 `DefWindowProc` 是省不掉的一步，没处理的消息必须交回系统，否则您连标题栏和边框都看不见，那些东西同样是消息画出来的。窗口销毁的时候咱们只做一件事：往消息队列里投一条 `WM_QUIT`（消息都在队列里排着，`GetMessage` 取的就是这里）。`PostQuitMessage` 之后进程还要走完 `WinMain` 剩下的几行，所以窗口销毁和进程退出是分开的两件事。

## 本站验收

您走完本站之后，手上的版本要过三条：

1. 两条命令编出了 `build/bin/bare_0_start_from_baremetal.exe`，双击能跑。
2. 窗口拖得动、缩得了、关得上。
3. 关掉窗口之后进程退得干净，任务管理器里查不到残留。

第三条正是消息循环里 0 和 -1 那个判断在替咱们守：判断写错的版本，任务管理器里挂着的进程就是反例。

## 下一站

窗口站住了，屏幕上还是空的。下一站咱们往里加三样东西：一个能打字的输入框，一个能点的按钮，一行会跟着变的字。加的办法您会觉得眼熟，它们用的还是 `CreateWindowEx`。咱们到 [控件也是窗口](1_internals_of_common_widgets.md) 里见。
