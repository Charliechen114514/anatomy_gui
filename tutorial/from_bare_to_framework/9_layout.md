---
title: 第 9 站 · 让代码算位置
---

# 第 9 站 · 让代码算位置

您把窗口从 720×480 拖到 1400×1000，编辑框跟着变宽了，按钮的宽度一点没变。宽窄的差别，源头是 `layout_controls` 里的算术。第 8 站收尾的时候，那套算术还是手写的：`kEditTop` 加高度加间距，一行一行地排下来，您改一处，后面跟着动的就是一片。本站治的是第四处别扭。参考实现躺在仓库的 `src/tutorial/from_bare_to_framework/9_layout/` 里，您照着本篇自己写，写完了再对照。本站往 `framework\` 里添的是 `layout.h` 加 `stack_layout.h`、`stack_layout.cpp`，`widget.h` 接上尺寸与策略的接线，别扭清单的第四处在这里收官。

## 改一个间距，要动好几处

上一站的 `layout_controls` 是这样的，咱们把七个常量和五行算术摆出来：

```cpp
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
```

顶上的七个常量管尺寸，中间夹着的五行算术管位置，底下四次 `set_bounds` 把算出来的中间量拼回去，拼完了您才看见控件落在哪。您很难一眼读出这些算术的结果，得自己在纸上把几个 `Top` 一路地算下来，算完了才知道按钮落在哪。它的毛病咱们在第 5 站数过，咱们站在这儿再看一遍会更清楚：

- 顺序写死在算术里。您要在按钮上面插一行静态文本，底下的 `Top` 连同 `set_bounds` 都得重算。
- 数字之间的关系没人看着。把 `kGap` 拨成 12，另外几处漏没漏，只能一个地方一个地方查。
- 四个控件重复了同样的活。每个都取上一块的底边，再加一个间距。

真正让咱们坐不住的是另一件事：控件自己想要的尺寸，和容器给它的位置，本来是分开的两件事，算术里却串成了一条链。

## 尺寸归节点，位置归容器

拍板的时候只留下一句话：基本的布局一开始就立好，别凑一个写死的排布，日后再补就贵了。于是咱们把排布抽成了一份策略，容器才是持有它的那一方，`framework\layout.h` 里写的只有一个纯虚函数：

```cpp
class Layout {
public:
    virtual void arrange(Widget& container, const Rect& area) = 0;
};
```

`Layout` 只留了一个 `arrange`，收下容器和容器手里的区域。控件不是从它派生的，它只认交上来的矩形。您想换一种排法的时候，换掉的是容器手里的策略，控件的代码一行不用动。框架里管尺寸和位置的两个词是 measure 和 arrange（量一量、摆一摆），您以后读别的布局代码都会碰到。代码里只出现了 `arrange`，尺寸的那一半由节点的 `preferred_size` 管。

咱们只写了一个实现：`StackLayout`，摞的方向从上往下，容器边距和邻居间距各要了一个参数：

```cpp
void StackLayout::arrange(Widget& container, const Rect& area) {
    int top = area.top + padding_;

    for (const auto& child : container.children()) {
        const Size& wanted = child->preferred_size();
        const int   kWidth = wanted.width > 0 ? wanted.width : area.width() - (padding_ * 2);

        child->set_bounds(Rect{.left   = area.left + padding_,
                               .top    = top,
                               .right  = area.left + padding_ + kWidth,
                               .bottom = top + wanted.height});
        top += wanted.height + gap_;
    }
}
```

`arrange` 里循环写的是 `for (const auto& child : container.children())`，树在这里第二次派上了用场，您头一次见到它的地方是上一站的冒泡。布局要容器做到的事只有一样，要的就是一串子节点。

## 节点只剩一句声明

到了节点这边，您只剩下一句声明要写。demo 的 `create_controls` 里，创建控件的几行下面跟着的是这个：

```cpp
    // Each node declares how big it wants to be; the layout decides where.
    edit_->set_preferred_size(Size{.width = 0, .height = 28});
    button_->set_preferred_size(Size{.width = 120, .height = 36});
    label_->set_preferred_size(Size{.width = 0, .height = 32});
    drawn_->set_preferred_size(Size{.width = 0, .height = 32});

    // One line describes the whole arrangement: twenty pixels of padding,
    // eight between neighbours.
    root_.set_layout(std::make_unique<StackLayout>(20, 8));
```

宽度填 0 的交给容器定，填了 120 的，宽度就固定下来了。编辑框填的是 0，您把窗口拉宽的时候它跟着变宽。按钮填的是 120，窗口拖到 1400 的时候它还是 120。节点报的是自己想要的尺寸，位置由布局算好了交给它，写控件的时候您不必知道它落在哪。

`preferred_size` 是咱们添的新概念，并不是把旧东西改了个名字。以前的控件不开口要尺寸，尺寸由父容器按常量算好了塞进去。添它是有代价的，每个用到的地方都得自己填一份。它同时是布局能跑起来的前提，缺了它，剩下的只有父容器硬给尺寸，手算年代的样子正是这样。

咱们让重排自动发生，靠的是 `Widget::set_bounds` 里的三行：

```cpp
void Widget::set_bounds(const Rect& bounds) {
    bounds_ = bounds;
    on_bounds_changed();

    // A container lays its children out again after every move, so nobody has
    // to remember to call the layout by hand.
    layout_children();
}
```

容器挪了位置，子节点也跟着重排了一遍，靠的就是 `layout_children()`。挂了布局的节点，`set_bounds` 之后的重排是自动的，您什么都不用做。

## 三十来行算术，剩六行

原来 `layout_controls` 的函数体有三十来行，咱们把算术全压在了里头。现在它成了这样：

```cpp
void DemoWindow::layout_controls() {
    // No arithmetic is left: hand the root the client area and let the layout
    // walk the tree. The ordering trap is gone with it - a node without a
    // native window simply has nothing to move yet.
    RECT client{};
    GetClientRect(handle(), &client);

    root_.set_bounds(Rect{.left   = 0,
                          .top    = 0,
                          .right  = client.right - client.left,
                          .bottom  = client.bottom - client.top});
}
```

您翻到函数体，只剩了六行。窗口报上来的只有客户区的大小，您把宽高交给根节点，排布的活归布局。

还有一处顺带的收成：`layout_controls` 开头那句 `if (edit_ == nullptr) return;` 被删掉了，窗口里的控件照样落在原来的位置。那句护栏防的是第一次 `WM_SIZE` 来得比子控件还早，从第 2 站起咱们一直背着它。布局算的只是节点的矩形，节点还没有窗口的时候，跳过去是 `NativeWidget::on_bounds_changed` 自己的事（它开头就查着空句柄）。咱们能删掉一项防御性检查，因为职责回到了该在的地方。

## 换了写法，没换几何

您把新旧两套算式并排对一遍：边距 20、间距 8、四个高度 28、36、32、32，按钮的宽是 120，其余的宽度交给容器减。旧算术算出的矩形，和 `StackLayout(20, 8)` 配上同一组 `preferred_size` 摆出的矩形，是逐项对得上的。您要是想亲眼看，把第 8 站和第 9 站的 exe 并排跑起来，控件落的位置一个像素都不差，布局换掉的是写法，排出来的几何没动。

## 这一层只写了一种布局

咱们只写了一种布局。`StackLayout` 够本线用了，布局抽象的价值要等第二种实现写出来了才看得清：横向的、网格的、绝对定位的，咱们一个都没写。接口立住了，用不上就不造了。

## 状态改了，界面没动

别扭清单走到这里划掉了四处：状态有了归属，加控件改成了一行，消息出了 `switch`，位置由布局算了出来。最后剩下的是状态改了界面不动，第 10 站治的是它。其实它跟结构没什么关系，问的是您手里的哪些活交给代码、哪些活留给自己惦记。

## 本站验收

1. `layout_controls` 里一个数字都不剩：函数只剩取客户区、递给根节点两件事，别扭清单第四处收官。
2. 缩放窗口的跟随关系没变：编辑框和标签跟着变宽，按钮保持 120，窗口拖大拖小都由布局摆。
3. 护栏下岗：第一次 `WM_SIZE` 来得再早，也只是让还没出生的节点白排一次，没人再需要防它。

## 下一站

五处别扭只剩最后一处了：点过按钮之后，自画的那行字换了内容却不肯动，报失效的活谁都没干过。下一站咱们把“记得重画”变成做不到的事：属性写值的时候，失效的请求自己往上冒。咱们到 [把记得重画变成做不到](10_property_repaint.md) 里见。
