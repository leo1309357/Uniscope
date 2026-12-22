/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#pragma once

#include "PhysicsMath.h"

#include <limits>
#include <vector>

namespace uniscope::d2::physics::detail {

// A fat AABB tree reuses a leaf while its tight box stays inside the proxy.
// The tree is an acceleration structure only. Solvers sort candidate keys.
class AabbTree {
    static constexpr int none = -1;
    struct Node {
        Aabb box{};
        ColliderId collider{};
        int parent = none;
        int left = none;
        int right = none;
        int height = 0;

        bool leaf() const { return left == none; }
    };

public:
    int insert(ColliderId id, Aabb box) {
        const int leaf = allocate();
        nodes_[leaf].collider = id;
        nodes_[leaf].box = expand(box, 0.06f);
        attach(leaf);
        return leaf;
    }

    void update(int index, Aabb tight) {
        const Aabb old = nodes_[index].box;
        if (old.min.x <= tight.min.x && old.min.y <= tight.min.y
            && old.max.x >= tight.max.x && old.max.y >= tight.max.y
            && perimeter(old) <= 3 * perimeter(expand(tight, 0.06f))) {
            return;
        }
        detach(index);
        nodes_[index].box = expand(tight, 0.06f);
        attach(index);
    }

    void remove(int index) {
        detach(index);
        free_.push_back(index);
    }

    template<class Callback>
    void query(Aabb box, const Callback& callback) const {
        if (root_ != none) {
            visit(root_, box, callback);
        }
    }

    void shift(Vec2 offset) {
        for (Node& node : nodes_) {
            node.box = {node.box.min - offset, node.box.max - offset};
        }
    }

private:
    static float perimeter(Aabb box) {
        const Vec2 size = box.max - box.min;
        return 2 * (size.x + size.y);
    }

    int allocate() {
        if (free_.empty()) {
            nodes_.emplace_back();
            return static_cast<int>(nodes_.size() - 1);
        }
        const int index = free_.back();
        free_.pop_back();
        nodes_[index] = {};
        return index;
    }

    template<class Callback>
    void visit(int index, Aabb box, const Callback& callback) const {
        const Node& node = nodes_[index];
        if (!intersects(box, node.box)) {
            return;
        }
        if (node.leaf()) {
            callback(node.collider);
            return;
        }
        visit(node.left, box, callback);
        visit(node.right, box, callback);
    }

    void replace_child(int parent, int old_child, int new_child) {
        if (parent == none) {
            root_ = new_child;
        } else if (nodes_[parent].left == old_child) {
            nodes_[parent].left = new_child;
        } else {
            nodes_[parent].right = new_child;
        }
        nodes_[new_child].parent = parent;
    }

    void refit(int index) {
        Node& n = nodes_[index];
        n.height = 1 + std::max(nodes_[n.left].height, nodes_[n.right].height);
        n.box = join(nodes_[n.left].box, nodes_[n.right].box);
    }

    int rotate(int lower, int upper, bool on_right) {
        Node& low = nodes_[lower];
        Node& high = nodes_[upper];
        const int a = high.left;
        const int b = high.right;
        const bool promote_a = nodes_[a].height >= nodes_[b].height;
        const int stay = promote_a ? a : b;
        const int transfer = promote_a ? b : a;
        replace_child(low.parent, lower, upper);
        high.left = lower;
        high.right = stay;
        low.parent = upper;
        if (on_right) {
            low.right = transfer;
        } else {
            low.left = transfer;
        }
        nodes_[transfer].parent = lower;
        refit(lower);
        refit(upper);
        return upper;
    }

    void fix_up(int index) {
        while (index != none) {
            refit(index);
            const Node& n = nodes_[index];
            const int balance = nodes_[n.right].height - nodes_[n.left].height;
            if (balance > 1) {
                index = rotate(index, n.right, true);
            } else if (balance < -1) {
                index = rotate(index, n.left, false);
            }
            index = nodes_[index].parent;
        }
    }

    void attach(int leaf) {
        if (root_ == none) {
            root_ = leaf;
            return;
        }
        int sibling = root_;
        const Aabb new_box = nodes_[leaf].box;
        while (!nodes_[sibling].leaf()) {
            const Node& node = nodes_[sibling];
            const float left_cost = perimeter(join(nodes_[node.left].box, new_box))
                - perimeter(nodes_[node.left].box);
            const float right_cost = perimeter(join(nodes_[node.right].box, new_box))
                - perimeter(nodes_[node.right].box);
            sibling = left_cost <= right_cost ? node.left : node.right;
        }
        const int grandparent = nodes_[sibling].parent;
        const int parent = allocate();
        nodes_[parent].left = sibling;
        nodes_[parent].right = leaf;
        nodes_[leaf].parent = parent;
        nodes_[sibling].parent = parent;
        replace_child(grandparent, sibling, parent);
        fix_up(parent);
    }

    void detach(int leaf) {
        const int parent = nodes_[leaf].parent;
        if (parent == none) {
            root_ = none;
            return;
        }
        const int grandparent = nodes_[parent].parent;
        const int sibling = nodes_[parent].left == leaf ? nodes_[parent].right : nodes_[parent].left;
        replace_child(grandparent, parent, sibling);
        nodes_[leaf].parent = none;
        free_.push_back(parent);
        fix_up(grandparent);
    }

    std::vector<Node> nodes_;
    std::vector<int> free_;
    int root_ = none;
};

} // namespace uniscope::d2::physics::detail
