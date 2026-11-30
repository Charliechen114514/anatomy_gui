---
title: 从裸 Win32 到框架 · 亲手重走
---

# 从裸 Win32 到框架

咱们从一个空窗口起手，一站一站地往上加东西。前半程是第 0 到第 5 站：咱们不碰任何封装，写下的每一行都是 Win32 本身，加满了六站，您手里是一个完整的裸 Win32 程序，身上攒下了五处别扭。后半程咱们从第 6 站开始，五处别扭一处一处地治，到第 10 章就全部治完了。第 11 章把裸版和框架版并排摆开了做对照，第 12 章是收尾的专题：一行绘制代码都没写的按钮，是怎么上屏的。五处别扭正是框架存在的理由，等您亲手治过一遍，读任何框架都能拿它当地图。

门槛不高：您会写一点 C++、能开一个命令行窗口就够了。工具链是跑在 Windows 上的 clang-cl 加 Ninja，装法写在仓库根 CMakeLists.txt 开头的注释里。您不需要读过任何 Win32 的东西，要是卡在了哪一站，就去旁边的书架补对应的那一块。

## 每一站都是一个能跑的 checkpoint

咱们的代码住在 `src/tutorial/from_bare_to_framework/` 下：每个编号目录是一站，目录里的代码编成一个独立的 exe，名字是 `bare_0_start_from_baremetal` 这样的。文章的编号和目录一一对应，您读到哪一站，就打开哪一站的目录对照着看。

咱们在仓库根上用两条命令构建：

```bash
cmake -G Ninja -B build -S .
cmake --build build -j
```

构建的产物落在 `build/bin/` 下。咱们只配置一次，往后加站的时候您按编号建目录放好代码，把构建的命令再跑一遍，CMake 就会认出新加的目录，构建的配置一行都不用动。

## 十三站走什么

| checkpoint 目录 | 文章 | 您加出什么 |
|:--|:--|:--|
| `0_start_from_baremetal` | [让窗口站住](0_start_from_baremetal.md) | 入口、窗口类、消息循环，一个站得住的空窗口 |
| `1_internals_of_common_widgets` | [控件也是窗口](1_internals_of_common_widgets.md) | 输入框、按钮、标签，还有它们报信的方式 |
| `2_computed_positions` | [位置是算出来的](2_computed_positions.md) | 布局函数加 WM_SIZE，窗口一缩放内容跟着重排 |
| `3_dpi_and_manifest` | [糊和丑，还有声明之后的另一半](3_dpi_and_manifest.md) | manifest 的两段声明，加 WM_DPICHANGED |
| `4_self_painted_line` | [自己画的那一行](4_self_painted_line.md) | 双缓冲自绘一行文字，外加一次改了状态画面不动 |
| `5_wrap_up` | [收官：五处别扭与三个练习](5_wrap_up.md) | 裸程收官，三个练习的参考实现 |
| `6_window_object` | [给窗口找个家](6_window_object.md) | 窗口对象，this 挂进窗口，第一处别扭收官 |
| `7_widget_tree` | [让控件成为一棵树](7_widget_tree.md) | 控件树加自动 ID，加控件缩成一行，第二处收官 |
| `8_event_routing` | [消息不再自己处理](8_event_routing.md) | 事件三件套，WndProc 退成翻译层 |
| `9_layout` | [让代码算位置](9_layout.md) | 布局策略，手算的魔数换成六行，第四处收官 |
| `10_property_repaint` | [把“记得重画”变成做不到](10_property_repaint.md) | 属性写值自动冒泡失效，第五处收官 |
| `11_two_ways` | [同一件事的两种写法](11_two_ways.md) | 裸版与框架版并排对照，加一个控件的代价实测 |
| `12_widget_on_screen` | [控件如何上屏](12_widget_on_screen.md) | 专题文章，不带代码站 |

十三站的参考实现全在仓库里：第 5 站放的是三个练习的答案，第 12 站是篇不带代码的专题，其余的各站都是一个目录加一个 exe。咱们建议的走法是您照着文章自己写，写完了再打开对应的目录对照，倒着来就成了对着参考实现描红。

## 卡在哪一站，去书架补哪一章

[native_win32](../native_win32/index.md) 是旁边的书架，六十几章的 Win32 基础。咱们不把它当前置条件，卡住了再回来翻：

| 卡在 | 去翻 |
|:--|:--|
| 第 0 站，程序本质与消息循环 | [Windows 程序的本质](../native_win32/0_ProgrammingGUI_Basic.md)、[消息机制与窗口创建](../native_win32/1_ProgrammingGUI_NativeWindows.md) |
| 第 1 站，标准控件与通知 | [标准控件](../native_win32/4_ProgrammingGUI_NativeWindows_Controls.md)、[WM_NOTIFY 通知消息](../native_win32/5_ProgrammingGUI_NativeWindows_WM_NOTIFY.md) |
| 第 2 站，窗口尺寸与布局 | [工具栏与状态栏的 WM_SIZE 布局](../native_win32/17_5_ProgrammingGUI_NativeWindows_ToolbarStatusBar.md) |
| 第 3 站，DPI 适配 | [DPI 适配专题](../native_win32/3_ProgrammingGUI_WhatAboutDPI.md) |
| 第 4 站，设备上下文与双缓冲 | [GDI 设备上下文](../native_win32/18_ProgrammingGUI_NativeWindows_GDI_HDC.md)、[GDI 双缓冲技术](../native_win32/23_ProgrammingGUI_NativeWindows_GDI_DoubleBuffer.md) |
| 第 6 站，窗口对象与系统消息 | [消息机制与窗口创建](../native_win32/1_ProgrammingGUI_NativeWindows.md)、[常用系统消息](../native_win32/2_ProgrammingGUI_NativeWindows_2.md) |
| 第 7 站，控件树与通知 | [更多控件](../native_win32/8_ProgrammingGUI_NativeWindows_MoreControls.md)、[WM_NOTIFY 通知消息](../native_win32/5_ProgrammingGUI_NativeWindows_WM_NOTIFY.md) |
| 第 8 站，事件路由 | [消息机制补充](../native_win32/59_ProgrammingGUI_NativeWindows_MsgMechanism.md) |
| 第 9 站，布局与坐标 | [DPI 适配专题](../native_win32/3_ProgrammingGUI_WhatAboutDPI.md) |
| 第 10 站，绘制与失效 | [GDI 双缓冲技术](../native_win32/23_ProgrammingGUI_NativeWindows_GDI_DoubleBuffer.md)、[Alpha 混合与透明效果](../native_win32/25_ProgrammingGUI_Graphics_GDI_AlphaBlend.md) |
| 第 11 站，加控件对照 | [Owner-Draw 控件](../native_win32/48_ProgrammingGUI_Graphics_CustomCtrl_OwnerDraw.md)、[命中测试与鼠标事件路由](../native_win32/50_ProgrammingGUI_Graphics_CustomCtrl_HitTest.md) |
| 第 12 站，上屏原理 | [GDI 设备上下文](../native_win32/18_ProgrammingGUI_NativeWindows_GDI_HDC.md)、[Direct2D 架构与资源体系](../native_win32/29_ProgrammingGUI_Graphics_Direct2D_Architecture.md)、[DirectWrite 高质量文字排版](../native_win32/32_ProgrammingGUI_Graphics_DirectWrite_Typography.md) |
