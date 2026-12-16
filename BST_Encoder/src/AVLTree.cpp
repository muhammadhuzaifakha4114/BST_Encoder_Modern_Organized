#include "AVLTree.h"
#include <chrono>

void AVLTree::update(Item* n) {
    int l = heightOf(n->left), r = heightOf(n->right);
    n->height = 1 + (l > r ? l : r);
}
AVLTree::Item* AVLTree::rotateLeft(Item* n) {
    Item* p = n->right;
    n->right = p->left; p->left = n;
    update(n); update(p);
    return p;
}
AVLTree::Item* AVLTree::rotateRight(Item* n) {
    Item* p = n->left;
    n->left = p->right; p->right = n;
    update(n); update(p);
    return p;
}
AVLTree::Item* AVLTree::insertAt(Item* n, char key, char value) {
    if (!n) return new Item{key, value, 1, nullptr, nullptr};
    if (key < n->key) n->left = insertAt(n->left, key, value);
    else if (key > n->key) n->right = insertAt(n->right, key, value);
    else return n;                                  // duplicate
    update(n);
    int balance = heightOf(n->left) - heightOf(n->right);
    if (balance > 1) {                              // left heavy (LL or LR)
        if (key > n->left->key) n->left = rotateLeft(n->left);
        return rotateRight(n);
    }
    if (balance < -1) {                             // right heavy (RR or RL)
        if (key < n->right->key) n->right = rotateRight(n->right);
        return rotateLeft(n);
    }
    return n;
}
void AVLTree::destroy(Item* n) {
    if (!n) return;
    destroy(n->left); destroy(n->right);
    delete n;
}
bool AVLTree::search(char key, char& value, int& visited) const {
    visited = 0;
    for (Item* n = root; n; n = key < n->key ? n->left : n->right) {
        ++visited;
        if (key == n->key) { value = n->value; return true; }
    }
    return false;
}

Comparison compareTrees(const BST& bst) {
    using Clock = std::chrono::steady_clock;
    AVLTree avl;
    auto pairs = bst.toVector(1);
    for (auto& p : pairs) avl.insert(p.first, p.second);

    Comparison c = {(int)pairs.size(), bst.height(), avl.height(), 0, 0, 0, 0, 0, 0};
    if (pairs.empty()) return c;
    char v = 0;
    int visited = 0;
    for (auto& p : pairs) {
        std::vector<char> path;
        bst.searchPath(p.first, v, path);
        avl.search(p.first, v, visited);
        int b = (int)path.size();
        c.bstAverage += b; c.avlAverage += visited;
        if (b > c.bstWorst) c.bstWorst = b;
        if (visited > c.avlWorst) c.avlWorst = visited;
    }
    c.bstAverage /= c.keys; c.avlAverage /= c.keys;

    const int ROUNDS = 5000;
    volatile int sink = 0;           // stops the loops being optimised away
    auto t0 = Clock::now();
    for (int r = 0; r < ROUNDS; ++r)
        for (auto& p : pairs) sink = sink + bst.search(p.first, v);
    auto t1 = Clock::now();
    for (int r = 0; r < ROUNDS; ++r)
        for (auto& p : pairs) sink = sink + avl.search(p.first, v, visited);
    auto t2 = Clock::now();
    double n = (double)ROUNDS * c.keys;
    c.bstNs = std::chrono::duration<double, std::nano>(t1 - t0).count() / n;
    c.avlNs = std::chrono::duration<double, std::nano>(t2 - t1).count() / n;
    return c;
}
