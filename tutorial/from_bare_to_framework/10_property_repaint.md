---
title: 第 10 站 · 把“记得重画”变成做不到
---

# 第 10 站 · 把“记得重画”变成做不到

第 9 站收官的时候，别扭清单只剩最后一处了：点过按钮之后，自画的那行字换了内容却不肯动。本站治的是它，治法写在标题里了：让“记得重画”这件事变成做不到的事。参考实现躺在仓库的 `src/tutorial/from_bare_to_framework/10_property_repaint/` 里，您照着本篇自己写，写完了再对照。本站往 `framework\` 里添的是 `property.h`，`widget.h` 接上报失效的通路，`platform\` 那边的 `window.h` 只添一个小方法。

## 点一下按钮，画着的那行字停在原处

症状您从第 4 站起就熟：您在输入框里敲进几个字再按下按钮，系统画的 STATIC 换上了新内容，可程序自己画的那行字一动不动，屏幕上还挂着启动时写下的那句“（这行字是本程序自己画的，还没被更新过）”。第 9 站的点击处理是这样的：

```cpp
    label_->set_text(kText);
    lstrcpynW(drawn_text_, kText.c_str(), kTextCapacity);
```

头一行交给了系统，`SetWindowTextW` 在内部把控件标成了脏，系统随后重画了整个控件。第二行的活是咱们自己干的，它只把字符串拷进了 `drawn_text_`，从头到尾没有一块矩形变成脏的。

补一句 `InvalidateRect(hwnd, &g_drawn_rect, TRUE)` 就够了，咱们偏偏一直没写，遗漏是故意留的，为的是让它自己露出来。漏掉重画的写法不带任何提示：程序照样编译通过，窗口照样弹了出来，屏幕上悄悄地停在旧状态，输出窗口里没有任何报错的痕迹。往后每多一个要显示的东西，您就多一处要记得手动失效的地方。

这个错的根子不在逻辑上，数据确实更新了，落空的只是重画那一步。所以咱们不打算靠提醒自己下次记得，修法是把重画变成一件不需要人记着的事。

## 从写下一个值，到 InvalidateRect 被调用

链条的起点是一个会通知的值，咱们把它做成了 `Property<T>`（`framework\property.h`）：

```cpp
template <typename T>
class Property {
public:
    using Listener = std::function<void()>;

    [[nodiscard]] const T& value() const;
    void set(T new_value);                  // 值真的变了才通知
    void on_changed(Listener listener);
};
```

写值的是 `set`，挂监听的是 `on_changed`，读值的是 `value`，您从名字上就能看出各自干什么。`set` 里面还藏着一处很小的判断：

```cpp
        if (new_value == value_) {
            return;
        }
```

值没有变化的时候，`set` 直接返回了，通知省掉了，您看到的画面也不会重画一次。

值会通知了，咱们还得给通知找一条出路。节点对窗口和平台是一无所知的，它认得的只有父节点和根上的钩子，所以重画得写成一次往上走的过程（`widget.cpp`）：

```cpp
void Widget::invalidate() {
    // A rectangle is relative to the parent, so a node cannot compute its own
    // screen area yet. The whole client area is repainted instead: the M1
    // simplification, with damage regions arriving in M2.
    const Widget* root = this;
    while (root->parent_ != nullptr) {
        root = root->parent_;
    }
    if (root->repaint_ != nullptr) {
        root->repaint_();
    }
}
```

节点把请求交给了根，钩子由咱们在应用那边装上，咱们接通整条线只用两行。头一行在 demo 的 `create_controls` 里：

```cpp
    root_.set_repaint_handler([this] { invalidate(); });
```

第二行住的地方是 `platform\window.cpp`，您展开 `Window::invalidate()` 就能看到它的全部实现：

```cpp
void Window::invalidate() {
    InvalidateRect(hwnd_, nullptr, TRUE);
}
```

框架认的“要重画”和平台认的 `InvalidateRect`，在同一个函数里接上了头。您要是觉得这套搭法眼熟，那就对了：第 7 站讲 `NativeWidget::create` 为什么收 `parent_window` 的时候说过，`framework\` 是永远不能开口提 `HWND` 的，那座桥得由组合根（也就是您）在缝口亲手搭。这里是同一条缝上的第二座桥——`repaint_` 钩子住在纯框架的 `Widget` 里，装钩子的那行写在 demo（组合根），钩子背后才是平台那一层的 `InvalidateRect`。缝的搭法一模一样。

轮到那行字了，您会发现它成了一个会照顾自己的节点。接线写在节点自己的构造函数里：

```cpp
// A leaf that owns the text it paints. Wiring the invalidation inside the
// node is what removes pain point 5: forgetting the repaint stops being
// something a caller can do.
class DrawnLine : public Widget {
public:
    DrawnLine() {
        text.on_changed([this] { invalidate(); });
    }

    Property<std::wstring> text;
};
```

新增的代码一共三行，接线落进了节点内部，不再散到各个调用点上了。字是节点自己的了，demo 窗口身上那个 `drawn_text_` 成员从此就消失了，点击处理那边咱们只剩一行写值的调用：

```cpp
    drawn_->text.set(kText);
```

而 `paint()` 那边，您读到的仍然是 `drawn_->text.value()`，没有别的入口。demo 里连那行初始的“（这行字是本程序自己画的，还没被更新过）”都是用 `text.set` 写进去的，写值的路只有一条。抽象做完了，剩下的意思就一句：把调 `InvalidateRect` 从一件要人惦记的事，变成一件做不到的事。写入点已经不剩别的出口了，您把值写下去，重画就跟着排上了。

## 诚实的一节

`invalidate()` 走到根上就停了，根把整个客户区都交了出去，`InvalidateRect` 的第二个参数是 `nullptr`，咱们拿它表示没有矩形。矩形用的是父节点的坐标系，节点自己算不出它在屏幕上的位置，您真要算清楚的话，沿父链把偏移一层层加上去的活就躲不掉，咱们把它留给脏区补齐（只重画真正变脏的那一块）的那一天再说。窗口是按 720×480 建出来的，换了一行字，整块客户区就跟着重画了一次，双缓冲里 `BitBlt` 拷的也是整个客户区。粗粒度是明摆着的取舍。

`Property` 缺的是取消订阅这一环。`on_changed` 干的活只有往列表后面加，您想撤的时候撤不掉。本线里属性的宿主就是订阅者，两边的生命周期一致，暂时构不成什么问题。等哪天要订阅别人家的属性，`Connection` 那套东西就躲不掉了，那属于以后的事。

像素级的自动化验证，咱们没有做：截图比对的基准不稳定，DWM 的窗口淡入会让整片区域逐像素不同，量出来的结果不能作数。做到的是结构验证加端到端的点击链。至于那行字在屏幕上有没有真的换掉，还请您自己双击跑一次确认。

## 五层各自的位置

您把五层摆在一起看，各自管住的东西是这样的：

| # | 别扭 | 治它的那一站 |
|:--:|:---|:---|
| 1 | 状态无处安放，全是全局变量 | 第 6 站 · 窗口对象 |
| 2 | 加一个控件要改三处 | 第 7 站 · 控件树 |
| 3 | 消息处理挤在一个 `switch` 里 | 第 8 站 · 事件路由 |
| 4 | 位置全靠手算魔数 | 第 9 站 · 布局 |
| 5 | 状态改了界面不动 | **本站 · 属性与重画** |

五处别扭到本站就全部收官了。差的还剩一件事：咱们把裸版和框架版并排摆开，好好看一眼两版的差别，那是第 11 站的活。

## 本站验收

1. 点按钮，自画的那行字当场跟着换：别扭清单第五处收官，五处全清。
2. `drawn_text_` 从窗口类身上消失了：字是节点的属性，写值的那一行就是全部。
3. 同一个值写两遍，画面只重画一次：`set` 里那道等值检查在替您省活。

## 下一站

五层都齐了，最后一步是把第 4 站那个裸版 demo 和眼下的框架版并排摆开：同一个程序、两种写法，再加第四个控件的时候两边各要动几处，数一数就知道框架替咱们挡了多少活。咱们到 [同一件事的两种写法](11_two_ways.md) 里见。
