#ifndef DICT_AVL_H
#define DICT_AVL_H

#include "DictBST.h"

struct DictAVLNode
{
    DictEntry entry;
    int height;
    DictAVLNode* left;
    DictAVLNode* right;

    explicit DictAVLNode(const DictEntry& e)
        : entry(e), height(1), left(nullptr), right(nullptr) {}
};

struct DictAVLComparison
{
    int count = 0;
    int bstHeight = 0;
    int avlHeight = 0;
    double bstAvgCmp = 0.0;
    double avlAvgCmp = 0.0;
    int bstMaxCmp = 0;
    int avlMaxCmp = 0;
    double bstInsertUs = 0.0;
    double avlInsertUs = 0.0;
    double bstSearchUs = 0.0;
    double avlSearchUs = 0.0;
    int llRotations = 0;
    int rrRotations = 0;
    int lrRotations = 0;
    int rlRotations = 0;
};

// Separate AVL Dictionary implementation for comparing balanced vs unbalanced BSTs.
class DictAVL
{
private:
    DictAVLNode* root = nullptr;
    int nodeCount = 0;
    mutable int llCount = 0;
    mutable int rrCount = 0;
    mutable int lrCount = 0;
    mutable int rlCount = 0;

    static int heightOf(const DictAVLNode* n) { return n ? n->height : 0; }
    static int bfOf(const DictAVLNode* n) { return n ? heightOf(n->left) - heightOf(n->right) : 0; }
    static void updateHeight(DictAVLNode* n);

    DictAVLNode* rotateRight(DictAVLNode* y);
    DictAVLNode* rotateLeft(DictAVLNode* x);
    DictAVLNode* rebalance(DictAVLNode* n, bool trackType);

    DictAVLNode* insertRec(DictAVLNode* n, const DictEntry& e, bool& updated);
    DictAVLNode* removeRec(DictAVLNode* n, const std::string& key, bool& removed);
    static DictAVLNode* findMin(DictAVLNode* n);
    static void inorderRec(const DictAVLNode* n, std::vector<DictEntry>& out);
    static void destroy(DictAVLNode* n);

public:
    DictAVL() = default;
    ~DictAVL();
    DictAVL(const DictAVL&) = delete;
    DictAVL& operator=(const DictAVL&) = delete;

    void clear();
    bool insert(const DictEntry& entry, bool* updated = nullptr);
    bool remove(const std::string& word);
    bool search(const std::string& word, DictEntry& out, int* comparisons = nullptr) const;

    int height() const { return heightOf(root); }
    int size() const { return nodeCount; }
    bool balanceFactorOf(const std::string& word, int& bf) const;
    std::vector<DictEntry> inorder() const;

    int llRotations() const { return llCount; }
    int rrRotations() const { return rrCount; }
    int lrRotations() const { return lrCount; }
    int rlRotations() const { return rlCount; }
};

DictAVLComparison compareDictTrees(const DictBST& bst);

#endif // DICT_AVL_H
