#include "DictAVL.h"

#include <algorithm>
#include <chrono>

using std::string;
using std::vector;

DictAVL::~DictAVL()
{
    destroy(root);
}

void DictAVL::destroy(DictAVLNode* n)
{
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

void DictAVL::clear()
{
    destroy(root);
    root = nullptr;
    nodeCount = 0;
    llCount = rrCount = lrCount = rlCount = 0;
}

void DictAVL::updateHeight(DictAVLNode* n)
{
    if (n) n->height = 1 + std::max(heightOf(n->left), heightOf(n->right));
}

// Right rotation (used in LL and LR cases)
DictAVLNode* DictAVL::rotateRight(DictAVLNode* y)
{
    DictAVLNode* x = y->left;
    DictAVLNode* t2 = x->right;
    x->right = y;
    y->left = t2;
    updateHeight(y);
    updateHeight(x);
    return x;
}

// Left rotation (used in RR and RL cases)
DictAVLNode* DictAVL::rotateLeft(DictAVLNode* x)
{
    DictAVLNode* y = x->right;
    DictAVLNode* t2 = y->left;
    y->left = x;
    x->right = t2;
    updateHeight(x);
    updateHeight(y);
    return y;
}

DictAVLNode* DictAVL::rebalance(DictAVLNode* n, bool trackType)
{
    updateHeight(n);
    int bf = bfOf(n);

    if (bf > 1)
    {
        if (bfOf(n->left) >= 0)
        {
            if (trackType) llCount++;
            return rotateRight(n); // LL
        }
        if (trackType) lrCount++;
        n->left = rotateLeft(n->left); // LR
        return rotateRight(n);
    }

    if (bf < -1)
    {
        if (bfOf(n->right) <= 0)
        {
            if (trackType) rrCount++;
            return rotateLeft(n); // RR
        }
        if (trackType) rlCount++;
        n->right = rotateRight(n->right); // RL
        return rotateLeft(n);
    }

    return n;
}

DictAVLNode* DictAVL::insertRec(DictAVLNode* n, const DictEntry& e, bool& updated)
{
    if (!n)
    {
        updated = false;
        nodeCount++;
        return new DictAVLNode(e);
    }

    if (e.key < n->entry.key)
        n->left = insertRec(n->left, e, updated);
    else if (e.key > n->entry.key)
        n->right = insertRec(n->right, e, updated);
    else
    {
        updated = true;
        n->entry.word = e.word;
        n->entry.meaning = e.meaning;
        if (!e.category.empty()) n->entry.category = e.category;
        if (!e.example.empty()) n->entry.example = e.example;
        return n;
    }

    return rebalance(n, true);
}

bool DictAVL::insert(const DictEntry& entry, bool* updatedOut)
{
    DictEntry e = entry;
    e.word = DictBST::trim(e.word);
    e.meaning = DictBST::trim(e.meaning);
    if (e.word.empty() || e.meaning.empty()) return false;
    e.key = DictBST::toLower(e.word);
    if (e.category.empty()) e.category = "General English";

    bool updated = false;
    root = insertRec(root, e, updated);
    if (updatedOut) *updatedOut = updated;
    return true;
}

DictAVLNode* DictAVL::findMin(DictAVLNode* n)
{
    while (n && n->left) n = n->left;
    return n;
}

DictAVLNode* DictAVL::removeRec(DictAVLNode* n, const string& key, bool& removed)
{
    if (!n) return nullptr;

    if (key < n->entry.key)
        n->left = removeRec(n->left, key, removed);
    else if (key > n->entry.key)
        n->right = removeRec(n->right, key, removed);
    else
    {
        removed = true;
        if (!n->left || !n->right)
        {
            DictAVLNode* child = n->left ? n->left : n->right;
            delete n;
            nodeCount--;
            return child;
        }
        DictAVLNode* succ = findMin(n->right);
        n->entry = succ->entry;
        bool ignored = false;
        n->right = removeRec(n->right, succ->entry.key, ignored);
    }

    return rebalance(n, false);
}

bool DictAVL::remove(const string& word)
{
    string k = DictBST::toLower(DictBST::trim(word));
    if (k.empty()) return false;
    bool removed = false;
    root = removeRec(root, k, removed);
    return removed;
}

bool DictAVL::search(const string& word, DictEntry& out, int* comparisonsOut) const
{
    string k = DictBST::toLower(DictBST::trim(word));
    int cmp = 0;
    const DictAVLNode* cur = root;
    while (cur)
    {
        cmp++;
        if (k == cur->entry.key)
        {
            out = cur->entry;
            if (comparisonsOut) *comparisonsOut = cmp;
            return true;
        }
        cur = (k < cur->entry.key) ? cur->left : cur->right;
    }
    if (comparisonsOut) *comparisonsOut = cmp;
    return false;
}

bool DictAVL::balanceFactorOf(const string& word, int& bf) const
{
    string k = DictBST::toLower(DictBST::trim(word));
    const DictAVLNode* cur = root;
    while (cur)
    {
        if (k == cur->entry.key)
        {
            bf = bfOf(cur);
            return true;
        }
        cur = (k < cur->entry.key) ? cur->left : cur->right;
    }
    return false;
}

void DictAVL::inorderRec(const DictAVLNode* n, vector<DictEntry>& out)
{
    if (!n) return;
    inorderRec(n->left, out);
    out.push_back(n->entry);
    inorderRec(n->right, out);
}

vector<DictEntry> DictAVL::inorder() const
{
    vector<DictEntry> out;
    inorderRec(root, out);
    return out;
}

DictAVLComparison compareDictTrees(const DictBST& bst)
{
    DictAVLComparison res;
    vector<DictEntry> pre = bst.preorder();
    res.count = (int)pre.size();
    res.bstHeight = bst.height();
    if (pre.empty()) return res;

    // Measure BST insertion time in identical preorder shape
    DictBST benchBst;
    bool updated = false;
    auto b0 = std::chrono::steady_clock::now();
    for (size_t i = 0; i < pre.size(); i++)
        benchBst.insertIterative(pre[i].word, pre[i].meaning, pre[i].category, pre[i].example, updated);
    auto b1 = std::chrono::steady_clock::now();
    res.bstInsertUs = std::chrono::duration<double, std::micro>(b1 - b0).count();

    // Measure AVL insertion time on the same entries
    DictAVL avl;
    auto a0 = std::chrono::steady_clock::now();
    for (size_t i = 0; i < pre.size(); i++)
        avl.insert(pre[i]);
    auto a1 = std::chrono::steady_clock::now();
    res.avlInsertUs = std::chrono::duration<double, std::micro>(a1 - a0).count();
    res.avlHeight = avl.height();
    res.llRotations = avl.llRotations();
    res.rrRotations = avl.rrRotations();
    res.lrRotations = avl.lrRotations();
    res.rlRotations = avl.rlRotations();

    // Measure search comparisons & search time across all words (repeated for stable timing)
    const int REPS = (pre.size() < 200) ? 50 : 10;
    DictEntry out;
    long long bstTotalCmp = 0;
    int bstMaxCmp = 0;
    auto bs0 = std::chrono::steady_clock::now();
    for (int r = 0; r < REPS; r++)
    {
        for (size_t i = 0; i < pre.size(); i++)
        {
            int cmp = 0;
            benchBst.searchIterative(pre[i].word, out, &cmp);
            if (r == 0)
            {
                bstTotalCmp += cmp;
                if (cmp > bstMaxCmp) bstMaxCmp = cmp;
            }
        }
    }
    auto bs1 = std::chrono::steady_clock::now();

    long long avlTotalCmp = 0;
    int avlMaxCmp = 0;
    auto as0 = std::chrono::steady_clock::now();
    for (int r = 0; r < REPS; r++)
    {
        for (size_t i = 0; i < pre.size(); i++)
        {
            int cmp = 0;
            avl.search(pre[i].word, out, &cmp);
            if (r == 0)
            {
                avlTotalCmp += cmp;
                if (cmp > avlMaxCmp) avlMaxCmp = cmp;
            }
        }
    }
    auto as1 = std::chrono::steady_clock::now();

    res.bstAvgCmp = (double)bstTotalCmp / pre.size();
    res.avlAvgCmp = (double)avlTotalCmp / pre.size();
    res.bstMaxCmp = bstMaxCmp;
    res.avlMaxCmp = avlMaxCmp;
    res.bstSearchUs = std::chrono::duration<double, std::micro>(bs1 - bs0).count() / REPS;
    res.avlSearchUs = std::chrono::duration<double, std::micro>(as1 - as0).count() / REPS;
    return res;
}
