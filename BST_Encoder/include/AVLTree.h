#ifndef AVL_TREE_H
#define AVL_TREE_H
#include "BST.h"

class AVLTree {
    struct Item { char key, value; int height; Item *left, *right; };
    Item* root = nullptr;
    static int heightOf(Item* n) { return n ? n->height : 0; }
    static void update(Item* n);
    static Item* rotateLeft(Item* n);
    static Item* rotateRight(Item* n);
    static Item* insertAt(Item* n, char key, char value);
    static void destroy(Item* n);
public:
    AVLTree() = default;
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { destroy(root); }
    void insert(char key, char value) { root = insertAt(root, key, value); }
    bool search(char key, char& value, int& visited) const;
    int height() const { return heightOf(root); }
};

struct Comparison {
    int keys, bstHeight, avlHeight, bstWorst, avlWorst;
    double bstAverage, avlAverage, bstNs, avlNs;
};
// Builds an AVL tree from the BST's mappings and measures both.
Comparison compareTrees(const BST& bst);
#endif
