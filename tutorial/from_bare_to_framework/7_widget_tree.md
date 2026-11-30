---
title: 第 7 站 · 让控件成为一棵树
---

# 第 7 站 · 让控件成为一棵树

第 6 站把状态搬进了对象，别扭清单划掉了第一处，可加一个控件要动的地方还是三处（ID 常量、创建调用、消息分支），隔着几十行的距离彼此不认识。本站治的是第二处。参考实现躺在仓库的 `src/tutorial/from_bare_to_framework/7_widget_tree/` 里，您照着本篇自己写，写完了再对照。从本站起目录里多了一层 `framework\`：树本身住在那里，跟 Windows 打交道的翻译住在 `platform\`，这个分法咱们在下面还要专门讲。

## 三处改动隔着几十行

第 6 站的 demo 里，您多挂一个控件要改三处。您要动的头一处是 ID 常量，它排在 demo 文件的顶部：

```cpp
constexpr int kIdEdit   = 1001;
constexpr int kIdButton = 1002;
constexpr int kIdLabel  = 1003;
```

谁跟谁的配对全靠名字，唯一性得靠您手工保证。您要动的第二处是创建的那次调用，ID 在这里又出现了一遍，转换成 `HMENU` 的活还得您自己干：

```cpp
button_ = CreateWindowExW(0, L"BUTTON", L"显示", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, handle(),
                          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdButton)), instance,
                          nullptr);
```

您要动的第三处落在消息的分支里，判断条件把 ID 又写了一遍：

```cpp
if (LOWORD(wparam) == kIdButton && HIWORD(wparam) == BN_CLICKED) { ... }
```

您把这三段并排放在屏幕上，唯一的联系是同一个数字，而它出现了三次。多写几行并不是麻烦的地方，麻烦的是这三段彼此不认识，您改对一处也保证不了另外两处：常量抄错、两个 ID 写成了同一个值，编译器不会替您拦下来。创建调用漏了，`WM_COMMAND` 里的分支永远走不到，您得到的是一个点了没反应的按钮，而不是一条报错。分支漏了，控件照样显示出来了，点下去什么都没发生，也没有一行报错给您看。

还有两件更看不见的事。父子关系只活在创建时的那个次序里：谁是谁的子节点，全看创建时有没有把父窗口的句柄递进去，程序自己其实不知道这棵树长什么样，所以您既没法遍历所有控件，也没法按名字挑出其中的一个。生命周期靠的是约定：第 6 站的代码里没有一行销毁代码，父窗口销毁了，系统就把子控件一并收走了，所以咱们的 demo 不漏。您要在运行的时候摘掉一个控件，就得自己调 `DestroyWindow`、还得把 `button_` 那一排的指针清干净，漏掉了任何一半，手上剩下的是一个悬垂句柄。

## 一个节点，一棵树

这一层要的东西不多：您让每个控件成为树里的一个节点，让这棵树成为语言层面的事实。`framework\widget.h` 里的 `Widget` 长这样（去掉了注释）：

```cpp
class Widget {
public:
    Widget();
    virtual ~Widget()                = default;
    Widget(const Widget&)            = delete;
    Widget& operator=(const Widget&) = delete;

    Widget& add_child(std::unique_ptr<Widget> child);

    [[nodiscard]] Widget* parent() const;
    [[nodiscard]] const std::vector<std::unique_ptr<Widget>>& children() const;
    [[nodiscard]] int id() const;
    [[nodiscard]] Widget* find_by_id(int node_id);

    [[nodiscard]] const Rect& bounds() const;
    void set_bounds(const Rect& bounds);

protected:
    virtual void on_bounds_changed() {}

private:
    static int next_id_;

    int                                  id_     = 0;
    Widget*                              parent_ = nullptr;
    std::vector<std::unique_ptr<Widget>> children_;
    Rect                                 bounds_{};
};
```

摆到明面上的成员没有几个，您对着下面的表读一遍，就知道每个成员买到的是什么：

| 成员 | 它买到什么 |
|:---|:---|
| `children_` 是 `unique_ptr` 的容器 | 父节点析构等于整棵子树析构，销毁不再是一份要记得维护的清单 |
| `parent_` | 往上走的能力，遍历和查找都需要它 |
| `id()` | 构造时自动分配，没有任何地方需要手工维护常量 |
| `find_by_id` | 从任意节点往下找，深度优先递归，树很小，不值得优化 |

最要紧的一行管的是销毁，咱们看 `add_child` 的身子：

```cpp
Widget& Widget::add_child(std::unique_ptr<Widget> child) {
    child->parent_ = this;
    children_.push_back(std::move(child));

    // The tree owns the child from here: destroying the parent destroys the
    // whole subtree, with no hand-written teardown anywhere.
    return *children_.back();
}
```

父节点析构的时候，`children_` 里那些 `unique_ptr` 也跟着析构了，整棵子树跟着没了，您在任何地方都不必维护一张销毁清单。

## id 从节点走到消息

这一层省事的地方在 id 上，您从头到尾没写过一句赋值。创建控件窗口的时候，节点把自己的 id 交了出去，它就成了控件的 ID（`NativeWidget::create` 里的一行）：

```cpp
    hwnd_ = CreateWindowExW(extended_style_, class_name_, text_.c_str(), style_, 0, 0, 0, 0,
                            parent_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id())),
                            instance, nullptr);
```

所以您在 `WM_COMMAND` 里收到的整数，天生就是某个节点的 id，demo 的分支改成了这样：

```cpp
    case WM_COMMAND:
        // The control id is a node id, so the handler finds its node with one
        // lookup instead of comparing against memorized constants.
        if (HIWORD(wparam) == BN_CLICKED && root_.find_by_id(LOWORD(wparam)) == button_) {
            on_button_clicked();
            return 0;
        }
        break;
```

系统消息里的一个整数，和树里的一个节点，靠一次类型转换接上了。您不用再维护一张 ID 到对象的表，因为要找的节点本来就在树里。还有一处顺手的讲究：id 是从 1 起步的，0 被特意留空了，因为 `WM_COMMAND` 里的 `LOWORD(wparam)` 在某些情况下会是 0（菜单就是其中的一例），0 匹配不上任何真实的节点，您就省掉了一类特判。

## 有窗口的节点和没窗口的节点

树里现在挂上了两种叶子。带真窗口的一类交给系统画，`WS_EX_CLIENTEDGE` 的边框和命中测试都是系统给的。没有窗口的一类只占一个矩形，字得您自己画。demo 的创建代码里两种都有，头三行是带窗口的，最后两行挂的是那个不带窗口的：

```cpp
    edit_   = &add_native(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL);
    button_ = &add_native(0, L"BUTTON", L"显示", WS_CHILD | WS_VISIBLE);
    label_  = &add_native(0, L"STATIC", L"（系统画的 STATIC：会自己更新）", WS_CHILD | WS_VISIBLE);

    auto drawn = std::make_unique<Widget>();
    drawn_     = &root_.add_child(std::move(drawn));
```

您把那行自己画的字也挂进了树里，它没有自己的 HWND，而 id、父节点、`bounds()` 一样不缺。布局算出来的矩形交给它，绘制读完的也是同一个矩形，跟别的节点一视同仁。

> `NativeWidget` 为什么住在 `platform\` 而不在 `framework\`：仓库里定了一条线，您在 `framework\` 里找不到 `windows.h`。`NativeWidget` 手里攥着的 HWND 天生就是平台绑定的东西，所以它只能住在 platform 层。它继承的是框架层的 `Widget`，依赖方向是单向的：platform 方向的头文件能看见 framework 的声明，framework 那边就看不见 platform 了。

`NativeWidget` 替咱们把两件杂活收进了框架。头一件是销毁的活：析构函数里调 `DestroyWindow`，咱们拆到哪儿它就销到哪儿。另一件是字体的活：每个原生控件默认都补一条 `WM_SETFONT`，裸版里这行咱们要复制三遍，如今它是框架的默认行为。

## create 为什么收的是宿主窗口

看完上面的代码，您可能会问一个正中要害的问题：`NativeWidget::create(HWND parent_window, HINSTANCE instance)` 明明挂在树节点身上，为什么创建的时候要您把宿主窗口的句柄亲手递进来，而不是让它顺着树找父节点去拿？demo 里 `add_native` 的那句 `node.create(handle(), instance_)` 就是递句柄的地方。理由咱们分三层讲。

头一层是眼下的结构：第 7 站的树里没有窗口。`DemoWindow` 继承的是 `Window`，`root_` 只是它的一个成员，咱们沿着树边走到头能碰到的也只有 `Widget`，一步也迈不到 HWND 的那边。树和宿主窗口之间的桥，只能由组合根亲手搭（组合根就是组装各层、亲手递参数的那个位置，这里指 demo 的 `add_native`）。

第二层是身份的问题：树父和宿主父是两种不同的身份，今天它们因为整个程序只有一个窗口而恰好重合。您往树里放一个不带窗口的中间容器节点（比如一个光管分组的空节点），两种身份当场就分了家：树父换成了那个容器，宿主父还守着原来的 `HWND`。一个参数靠两个身份的恰好重合活着，它埋的就是一枚雷。

第三层说的就是层红线：`framework\` 永远不能开口提 `HWND` 的名字。您让 `create` 从树里推导宿主，推导的路径就得穿过纯框架层的节点，层红线当场就破了。`NativeWidget` 本来就是一条翻译缝：树这边说的是节点，Windows 那边说的是句柄，`parent_window` 是它翻译的头一件平台事实，由调用方在缝的入口处递给它，这正是它的位置。

咱们往远处看，真框架的做法是把窗口本身也并进树里，Qt 的 `QWidget::window()` 沿着树边就能走到宿主窗口，那走的是另一条路。本线的裁定是每个抽象对应一处当下的痛，把树父和宿主父合并掉的事，要等它真的疼了再做。等到子窗口被撤掉、输入统一归路由管的那一天，这个问题到时候会整个地溶解。眼下同一条缝上的第二座桥还等着架：第 10 站讲属性冒泡的时候，咱们会见到 `set_repaint_handler`，桥的搭法还是同一个套路。

## 一行写一个控件

咱们把组合根搭桥的活儿包在了 `add_native` 里，它是 demo 的私有方法之一：

```cpp
NativeWidget& DemoWindow::add_native(DWORD extended_style, const wchar_t* class_name,
                                     std::wstring text, DWORD style) {
    auto widget =
        std::make_unique<NativeWidget>(extended_style, class_name, std::move(text), style);

    NativeWidget& node = *widget;
    root_.add_child(std::move(widget));
    node.create(handle(), instance_);
    return node;
}
```

于是咱们把 `create_controls` 收成了短短几行，一个控件占一行的位置，ID、创建调用、销毁都不用管了：

```cpp
    edit_   = &add_native(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL);
    button_ = &add_native(0, L"BUTTON", L"显示", WS_CHILD | WS_VISIBLE);
    label_  = &add_native(0, L"STATIC", L"（系统画的 STATIC：会自己更新）", WS_CHILD | WS_VISIBLE);
```

点了之后要干什么仍然得您自己写，那是业务的事。您跑一遍，窗口还是 720×480 的老样子，编辑框、按钮、静态文本三样都挂好了，底下那行字还是本程序自己画的。

咱们把两份代码摊开数一遍，总数是短的，代码反而长了：

| | 总行 | 纯代码 |
|:---|--:|--:|
| 第 4 站的裸版（`main.cpp`） | 248 | 145 |
| 框架版 demo（`app\demo.cpp`） | 242 | 159 |
| 框架层（`framework\` + `platform\`） | 485 | 210 |
| **合计** | **727** | **369** |

应用侧的纯代码比裸版多了 14 行，多出来的行花在哪儿，您翻开 `layout_controls` 就明白：

```cpp
    edit_->set_bounds(Rect{.left   = kMargin,
                           .top    = kEditTop,
                           .right  = kMargin + kContentWidth,
                           .bottom = kEditTop + kEditHeight});
```

这比裸版里那句 `SetWindowPos` 啰嗦了不少。clang-tidy 要求聚合类型写指定初始化器（`.left = ...` 的样子），clang-format 又把结果折成了好几行，您写的时候光标要在括号里跳四五次，读的人还得把五行重新拼回一行。这是一处还没磨平的 API 毛刺，往后每次写 `set_bounds` 您都会碰到它。`framework\widget.h` 的 96 行里您只找得到 26 行代码，多出来的都给了 doxygen，这是仓库对头文件的要求。

`if (... == button_)` 那句分支您还得写。ID 常量、创建调用、销毁代码都没了，而某次点击要办什么事，那是应用自己的业务逻辑。业务分支怎么写得优雅，是下一站事件路由的事。

## 树已经在了，布局还没用上

第 5 站留下的五处别扭，现在划掉了两个：状态有了归属，加控件缩成了一行。您手上还剩的三个是：挤在同一个 `switch` 里的消息处理，靠手算魔数摆出来的位置，跟不上状态的界面。第 8 站的事件路由处理的是 `switch`，认领剩下两个的是第 9 和第 10 两站。

布局的处境有点意思：树已经能遍历了，布局已经能顺着这棵树往下排了。您翻到 `layout_controls` 里，看到的还是一行一行手算的魔数，`kEditTop` 还是 `kMargin` 加出来的。到了第 9 站，这些常数就从树上算出来了。

## 本站验收

1. 加一个控件只剩一行：您在 `create_controls` 里再挂一个 `add_native`，ID、销毁、字体都是节点自带的，别扭清单第二处收官。
2. 两种节点同树并存：输入框、按钮、标签是带窗口的，`drawn_` 是不带窗口的，`find_by_id` 对两种一视同仁。
3. `framework\` 目录里没有一处 `#include <windows.h>`：层红线立住了，树那边对 HWND 一无所知。

## 下一站

树已经在了，可 `WM_COMMAND` 到了 `handle_message` 里还是一段手写的分支，五个消息还是挤在同一个 `switch` 的老地方。下一站咱们把收和办分开：控件只答收不收的那半个问题，怎么办的那一半交给事件路由，`WndProc` 退成的是一条翻译层。咱们到 [消息不再自己处理](8_event_routing.md) 里见。
