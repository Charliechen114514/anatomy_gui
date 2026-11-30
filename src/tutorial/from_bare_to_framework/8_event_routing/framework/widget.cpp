#include "framework/widget.h"

#include <utility>

namespace {

// Ids start at 1: zero is reserved so a zeroed Win32 control id (or a stray
// default-constructed message parameter) never matches a real node.
constexpr int kFirstId = 1;

}  // namespace

int Widget::next_id_ = kFirstId;

Widget::Widget() : id_(next_id_++) {}

Widget& Widget::add_child(std::unique_ptr<Widget> child) {
    child->parent_ = this;
    children_.push_back(std::move(child));

    // The tree owns the child from here: destroying the parent destroys the
    // whole subtree, with no hand-written teardown anywhere.
    return *children_.back();
}

Widget* Widget::find_by_id(int node_id) {
    if (id_ == node_id) {
        return this;
    }
    for (auto& child : children_) {
        if (Widget* found = child->find_by_id(node_id); found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

bool Widget::accepts(const Event& /*unused*/) const {
    return true;
}

bool Widget::on_event(Event& event) {
    return handler_ != nullptr && handler_(event);
}

void Widget::set_handler(EventHandler handler) {
    handler_ = std::move(handler);
}

void Widget::set_bounds(const Rect& bounds) {
    bounds_ = bounds;
    on_bounds_changed();
}
