---
title: 第 8 站 · 消息不再自己处理
---

# 第 8 站 · 消息不再自己处理

第 7 站把控件挂成了树，加一个控件缩成了一行，可 `WM_COMMAND` 的分支还住在 `handle_message` 的 `switch` 里，谁想响应点什么，都得跑到那儿去挂上一段自己的分支。本站治的是第三处别扭。参考实现躺在仓库的 `src/tutorial/from_bare_to_framework/8_event_routing/` 里，您照着本篇自己写，写完了再对照。本站往 `framework\` 里添的是三个文件：`event.h`、`event_router.h` 加 `event_router.cpp`，`widget.h` 也接上了事件的接线。布局还是手算的魔数，自画的那行也照旧不更新，两处别扭留给后面的两站。

## 一个 case 开始替所有人做决定

您翻回第 7 站收尾的地方，一次点击是这么接住的：

```cpp
case WM_COMMAND:
    if (HIWORD(wparam) == BN_CLICKED && root_.find_by_id(LOWORD(wparam)) == button_) {
        on_button_clicked();
        return 0;
    }
    break;
```

`if` 里塞了两问。头一问认的是 `BN_CLICKED`，另一问靠 `find_by_id` 认出 `LOWORD(wparam)` 给的 id。两问都过了，剩下的才是您熟悉的 `on_button_clicked()` 的事。

这两问干的是不同的事：头一问把 Win32 的通知翻成“某个控件被点了”，第二问负责把消息交到该收的控件手上。`on_button_clicked()` 管的是第三件事，而这件事只有应用自己清楚。麻烦的地方在于它们住在一起，三样东西挤进了同一个 `case`，您改一件，另外两件也跟着变了：

- 加一个会响应的控件，您得跑到文件另一头去找 `switch`，再塞一个分支进去。
- 往上冒泡这类规则没有固定的住处，每多出一种事件，都要在 `switch` 里重新想一遍。
- 控件收不收、处理没处理，答案散落在窗口过程的各个分支里，不在控件身上。

窗口过程本来是给系统消息留的接收处，您走到这一步会看到它变成了整个程序的调度中心：什么分支都能往里头塞。

## 控件只回答两个问题

路由搬走了以后，您手里能问控件的只剩两句话：头一句问的是“我收不收”，第二句问的是“我处理了没有”。这两句话落进了代码，控件手里就得有一个能装它的东西，`framework\event.h` 里的声明不长：

```cpp
enum class EventKind {
    Click,
    TextChanged,
};

class Event {
public:
    Event(EventKind kind, Widget* target);

    [[nodiscard]] EventKind kind() const;
    [[nodiscard]] Widget* target() const;
    [[nodiscard]] bool handled() const;
    void mark_handled();
};
```

`EventKind` 只留了 `Click` 和 `TextChanged` 两个值，够这一层示范用的，眼下 demo 里真正发出去的只有 `Click`。真正决定路由器要不要接着往上走的，是 `handled_` 那个旗子：写它的是 `mark_handled()`，读它的是 `handled()`。两个虚函数的签名也不长，您看 `widget.h` 里的这两行：

```cpp
    [[nodiscard]] virtual bool accepts(const Event& event) const;
    virtual bool on_event(Event& event);
```

`accepts` 回答的是头一句，`on_event` 回答的是第二句。默认的实现在 `widget.cpp` 里，短得您一口就能读完：

```cpp
bool Widget::accepts(const Event& /*unused*/) const {
    return true;
}

bool Widget::on_event(Event& event) {
    return handler_ != nullptr && handler_(event);
}
```

默认的谁也都收。收下之后跑的活装在 `handler_` 里，安装它的活归 `set_handler`。两条答案凑到了一起，您就能看出路由器凭什么停下来了。

## 分派有了固定的住处

路由规则归了 `EventRouter`，控件再也碰不到它了。您要守的只有一条：从目标节点出发，沿着父链一级级地往上走，谁认领了就停在谁那里。

```cpp
bool EventRouter::dispatch(Event& event) const {
    // Walk from the target towards the root. A node that does not accept the
    // event is skipped without stopping the walk.
    for (Widget* node = event.target(); node != nullptr; node = node->parent()) {
        if (!node->accepts(event)) {
            continue;
        }
        if (node->on_event(event)) {
            event.mark_handled();
            return true;
        }
    }
    return false;
}
```

您留意 `for` 的第三段，它写的是 `node = node->parent()`。那段写成了自增的样子，做的却是整条父链的遍历，第 7 站搭好的父子关系，到这里才真的被用上。不认领的节点会被跳过，而冒泡不会因为这一跳断了。您把断点打在 `dispatch` 里，会看到循环体只走了一次：`node` 指的就是那颗按钮，`on_event` 返回的是 true，`mark_handled()` 的调用紧跟在后，父链上什么都没动。冒泡这一段修好了，而本站的按钮还用不上它，开工的机会留给以后。

## 窗口过程退成翻译层

`WM_COMMAND` 进了窗口过程以后，您手上只剩翻译这一件事。系统发来的通知在这里被翻成“某个控件的单击”，分派那一步交给了路由器，demo 的分支改成了这样：

```cpp
    case WM_COMMAND:
        // The window procedure is a translation layer now, not a decision
        // maker: turn the Win32 notification into a framework event and let
        // the router find somebody willing to handle it.
        if (HIWORD(wparam) == BN_CLICKED) {
            if (Widget* target = root_.find_by_id(LOWORD(wparam)); target != nullptr) {
                Event event(EventKind::Click, target);
                if (router_.dispatch(event)) {
                    return 0;
                }
            }
        }
        break;
```

它不再知道哪个节点是按钮了，也不再管点下去该做什么了。您留给窗口过程的只有一句话：把系统的话翻成框架的话。

## 干活的那一行和按钮挨着了

按钮干什么活，写在它出生的地方。咱们看 `create_controls`：三行 `add_native` 的下面紧跟着这一段：

```cpp
    // What the button does lives next to where the button is created, not in
    // a switch far below. Adding a control and teaching it to react are now
    // the same edit.
    button_->set_handler([this](Event& event) {
        if (event.kind() != EventKind::Click) {
            return false;
        }
        on_button_clicked();
        return true;
    });
```

创建控件的那一行，离挂处理器的那一句只有两行的距离。要改按钮的行为，您改的就是这一段，不必再跳到文件别处去找 `switch` 了。第 7 站把加控件从三处压到了一处，会响应的那一半还留在另一头的 `switch` 里，本站把那一半也搬回来了。

程序跑起来的时候，您在编辑框里敲了几个字，按下那颗写着 `显示` 的按钮，上面 STATIC 那行立刻换了字，下面自己画的那行也跟着换了。窗口开出来还是 720×480 的老样子，两行字分给了两条不同的路，而按钮只有 `on_button_clicked()` 一个入口。您把 `set_handler` 那几句注释掉了，编译这一关还是过得去的，点下去什么反应都没有，编译器什么也不说，运行时什么也不说，少掉的那一行只有您自己清楚。

## 这一层没做干净的地方

`EventKind` 是一张要人维护的表。您每加进一个值，某个处理器里就多了一次判断，枚举更像一张框架的能力清单，本站只留了两个值，咱们没有为了对称去凑数。

路由现在的起点落在目标节点上，命中测试（算出点子落在谁身上的那一步）还没轮到咱们做：原生控件的落点由系统算好了，消息也由系统直接投给该收的控件，路由器省掉了最难的一步。等输入被接管过来的那一天，命中测试就该搬进 `EventRouter` 了，那是本线之外的事。

`set_handler` 定下的是一对一，一个节点身上只挂了它一个处理器。您真把它做全了，`set_handler` 会演化成 `Signal<T>` 那样的东西，那是挂多位订阅者的写法，每位订阅者都有自己的回调。本站的按钮只需要一件事，咱们就没有做订阅者列表，真要用上的时候再加。

别扭清单上的前三处，走到这一步咱们都能划掉了，剩下的位置和重画归后面两站。

## 本站验收

1. `handle_message` 里再没有控件的名字：`WM_COMMAND` 分支认不出按钮，它只做翻译和分派，别扭清单第三处收官。
2. 加一个会响应的控件不用再碰 `switch`：您给新节点 `set_handler` 一段，行为就跟着节点走了。
3. 冒泡的通路在：把断点打进 `dispatch`，看循环怎么从按钮走到 `root_` 再停下（本站的按钮一步就停，走满父链的机会留给以后）。

## 下一站

控件收事件的事理顺了，可 `layout_controls` 里那套手算的加法还在：`kEditTop` 加高度加间距，一行一行排下来的算术。下一站咱们让布局代码自己算，三十来行的算术换成六行：[让代码算位置](9_layout.md)。
