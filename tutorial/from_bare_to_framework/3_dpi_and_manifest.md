---
title: 第 3 站 · 糊和丑，还有声明之后的另一半
---

# 第 3 站 · 糊和丑，还有声明之后的另一半

您在第 2 站拿到了缩放自如、控件跟着重排的窗口，代码住的地方是 `src/tutorial/from_bare_to_framework/2_computed_positions/`。本站的内容有点特别：主角是一份您还没看过眼的文件，构建里挂着的 manifest（随 exe 一起发行、向系统声明事项的小文件），它从第 0 站起就一直在替咱们挡病。咱们反着来：把药停了看症状，看清它挡的是什么，再接下它推给您的另一半活儿。做法跟上一站说的是同一套：您从第 2 站的代码自己往上加，类名和标题的编号换新，参考实现躺在仓库的 `src/tutorial/from_bare_to_framework/3_dpi_and_manifest/` 里，加完了再对照。

## 两个症状，一处病根

manifest 是构建挂在每个 checkpoint 上的，文件的位置是 `src/tutorial/from_bare_to_framework/app.manifest`，全体 checkpoint 共用的是同一份。想看到它挡住的病，咱们把它临时摘下来跑一次。

咱们打开 `src/tutorial/from_bare_to_framework/CMakeLists.txt`，找到创建目标的那行，把行尾的 `app.manifest` 删掉：

```cmake
add_executable(bare_${checkpoint} WIN32 ${sources} app.manifest)
```

咱们把它改成下面这样：

```cmake
add_executable(bare_${checkpoint} WIN32 ${sources})
```

咱们再跑一遍 `cmake --build build -j`（CMakeLists 变了之后 CMake 会自己重新配置），把 `bare_3_dpi_and_manifest.exe` 拖到一台缩放比例不是 100% 的显示器上，比如 150% 的。您能看到的症状是两个：窗口整体是发虚的，像蒙了一层雾。按钮的样式停在 Windows 95 的年代。看着无关的两个症状出自同一处，程序的 exe 里少了 manifest。

您要是只有一块屏幕，也有替代的做法：把系统的显示缩放从 100% 调到 150% 再跑这个 exe，看到的是同一种发虚。看完把 `app.manifest` 挂回 `CMakeLists.txt` 的那一行、重新构建，症状就消失了。

## manifest 里的两段声明

摘下来又挂回去的文件，咱们看它身体里的两段声明，文件开头那几行身份说明就不贴了：

```xml
<dependency>
  <dependentAssembly>
    <assemblyIdentity type="win32" name="Microsoft.Windows.Common-Controls"
                      version="6.0.0.0" processorArchitecture="*"
                      publicKeyToken="6595b64144ccf1df" language="*"/>
  </dependentAssembly>
</dependency>
<application xmlns="urn:schemas-microsoft-com:asm.v3">
  <windowsSettings>
    <dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true/pm</dpiAware>
    <dpiAwareness xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">PerMonitorV2</dpiAwareness>
  </windowsSettings>
</application>
```

两段挡的病各是一种。application 那段（XML 里靠下的）声明进程是 per-monitor DPI 感知的（DPI 说的是屏幕的像素密度，显示器的缩放比例跟着它定）：每台显示器各自的缩放比例，程序都是知道的，应对的活儿也自己干了。不声明的话，系统拿您的窗口当位图拉伸，于是就有了糊。声明之后系统就不拉伸了，改为发 `WM_DPICHANGED` 让您自己处理。dependency 那段（靠上的）声明依赖 Common Controls v6，不声明的话，`BUTTON`、`EDIT` 走的是 XP 之前那套画法，于是就有了丑。

`dpiAware` 和 `dpiAwareness` 是新旧两代的写法，一个 2005 年的、一个 2016 年的，咱们两行都写上，新老系统读到的都会是同一个意思。

它怎么进的 exe：`CMakeLists.txt` 里 `add_executable` 那行把 `app.manifest` 列在源文件的位置上，合进 exe 的工作是链接器做的。从第 0 站起的每个 checkpoint 都带着它，这就是咱们一直没见过糊和丑的原因。

## 声明之后的另一半：WM_DPICHANGED

声明了 DPI 感知，另一半的活得您自己接。上一站的结尾咱们已经预告过这组症状：把窗口拖到缩放比例不同的显示器上，系统递过来的是一条 `WM_DPICHANGED`，咱们的 `WndProc` 里没有这个分支，什么也不做，窗口就大出了一圈、位置错开。您要是只有一块屏幕，把系统的缩放比例改一下再改回来，收到的会是同样的消息。

补救的分支是这一段，咱们把它添进 `WndProc` 的 `switch`：

```cpp
case WM_DPICHANGED: {
    // The other half of the DPI bill. Declaring per-monitor awareness in
    // the manifest means the window must resize itself when the system
    // moves it to a monitor with a different scale. Windows hands over a
    // suggested rectangle in lParam and expects SetWindowPos back; the
    // WM_SIZE that follows re-runs layout_controls.
    // NOLINTBEGIN(performance-no-int-to-ptr)
    const auto* suggested = reinterpret_cast<const RECT*>(lParam);
    // NOLINTEND(performance-no-int-to-ptr)
    SetWindowPos(hwnd, nullptr, suggested->left, suggested->top,
                 suggested->right - suggested->left, suggested->bottom - suggested->top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    return 0;
}
```

系统已经替您算好了新尺寸：新的位置和大小装在 `lParam` 指向的那个 `RECT`（装着四条边的矩形结构）里，等的就是一次 `SetWindowPos`。补上这个分支您再去拖，窗口就按建议的矩形改了自己的位置和大小。后面跟来的 `WM_SIZE` 会重跑 `layout_controls`，三个控件也跟着落位了。

还有一处局限咱们得知道：布局那边的代码里没有 DPI 的位置。控件的高度、间距都是像素写死的，跨过显示器的窗口只会整体变大，控件的字不会跟着变。

## 本站验收

1. 高 DPI 显示器上不糊：manifest 挂着的时候，150% 的屏幕上文字是清晰的。
2. 不错位：把窗口拖到缩放比例不同的显示器上（或改系统缩放），窗口按建议的矩形改大小，控件跟着落位。
3. 停药实验做过一遍：摘掉 `app.manifest` 看到糊和丑，挂回去症状消失。

## 下一站

屏幕上的三样控件，像素全是系统画的，咱们一行绘制代码都没写过。下一站咱们自己画一行字，用的家伙是 `WM_PAINT` 加双缓冲，并且亲眼看看改了数据、画面不动长什么样：[自己画的那一行](4_self_painted_line.md)。
