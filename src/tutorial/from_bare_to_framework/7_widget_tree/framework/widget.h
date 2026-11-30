/**
 * @file widget.h
 * @brief A node in the widget tree.
 */

#pragma once

#include <memory>
#include <vector>

#include "framework/geometry.h"

/**
 * @brief A node in the widget tree.
 *
 * This layer answers pain point 2. A control used to cost three scattered
 * edits: an id constant, a CreateWindowExW call and a branch in the message
 * handler. Now it costs one node.
 *
 * Layer rule: nothing under framework/ includes windows.h. Anything that owns
 * a native handle lives in the platform layer and derives from this class.
 */
class Widget {
public:
    Widget();
    virtual ~Widget()                = default;
    Widget(const Widget&)            = delete;
    Widget& operator=(const Widget&) = delete;

    /**
     * @brief Take ownership of a child node.
     *
     * @param[in] child The node to attach.
     * @return A reference to the attached child, for chaining.
     */
    Widget& add_child(std::unique_ptr<Widget> child);

    /**
     * @brief Read the node that owns this one.
     *
     * @return The parent, or nullptr for the root.
     */
    [[nodiscard]] Widget* parent() const { return parent_; }

    /**
     * @brief Read the children.
     *
     * @return The owned children, in insertion order.
     */
    [[nodiscard]] const std::vector<std::unique_ptr<Widget>>& children() const { return children_; }

    /**
     * @brief Read the node's identity.
     *
     * @return An id handed out at construction, unique inside the process.
     */
    [[nodiscard]] int id() const { return id_; }

    /**
     * @brief Find a node by id.
     *
     * @param[in] node_id The id to look for.
     * @return The matching node, or nullptr. Searches this subtree depth first.
     */
    [[nodiscard]] Widget* find_by_id(int node_id);

    /**
     * @brief Read the node's rectangle.
     *
     * @return The rectangle, in the parent's coordinate space.
     */
    [[nodiscard]] const Rect& bounds() const { return bounds_; }

    /**
     * @brief Move and resize the node.
     *
     * @param[in] bounds The new rectangle, in the parent's coordinate space.
     */
    void set_bounds(const Rect& bounds);

protected:
    /**
     * @brief Runs after the bounds change.
     *
     * A subclass overrides this to move whatever native object it owns.
     */
    virtual void on_bounds_changed() {}

private:
    static int next_id_;

    int                                  id_     = 0;
    Widget*                              parent_ = nullptr;
    std::vector<std::unique_ptr<Widget>> children_;
    Rect                                 bounds_{};
};
