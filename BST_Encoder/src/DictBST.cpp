#include "DictBST.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <queue>
#include <random>

using std::string;
using std::vector;

DictBST::~DictBST()
{
    destroy(root);
}

void DictBST::destroy(DictNode* node)
{
    if (!node) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void DictBST::clear()
{
    destroy(root);
    root = nullptr;
    nextId = 1;
    resetSearchStats();
}

void DictBST::resetSearchStats()
{
    totalComparisons = 0;
    successfulSearches = 0;
    unsuccessfulSearches = 0;
}

string DictBST::toLower(const string& s)
{
    string out = s;
    for (size_t i = 0; i < out.size(); i++)
        out[i] = (char)std::tolower((unsigned char)out[i]);
    return out;
}

string DictBST::trim(const string& s)
{
    size_t a = 0;
    while (a < s.size() && std::isspace((unsigned char)s[a])) a++;
    size_t b = s.size();
    while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

int DictBST::levenshtein(const string& a, const string& b)
{
    const string sa = toLower(a);
    const string sb = toLower(b);
    const size_t n = sa.size();
    const size_t m = sb.size();
    if (n == 0) return (int)m;
    if (m == 0) return (int)n;

    vector<int> prev(m + 1), curr(m + 1);
    for (size_t j = 0; j <= m; j++) prev[j] = (int)j;

    for (size_t i = 1; i <= n; i++)
    {
        curr[0] = (int)i;
        for (size_t j = 1; j <= m; j++)
        {
            int cost = (sa[i - 1] == sb[j - 1]) ? 0 : 1;
            int del = prev[j] + 1;
            int ins = curr[j - 1] + 1;
            int sub = prev[j - 1] + cost;
            curr[j] = std::min(del, std::min(ins, sub));
        }
        prev.swap(curr);
    }
    return prev[m];
}

DictEntry DictBST::toEntry(const DictNode* n)
{
    DictEntry e;
    if (!n) return e;
    e.id = n->id;
    e.word = n->word;
    e.key = n->key;
    e.meaning = n->meaning;
    e.category = n->category;
    e.example = n->example;
    e.favorite = n->favorite;
    return e;
}

// ---------- 1. Recursive Insertion ----------

DictNode* DictBST::insertRec(DictNode* node, const string& w, const string& k,
                             const string& m, const string& c, const string& ex,
                             bool fav, bool& updated, vector<string>* path)
{
    if (!node)
    {
        updated = false;
        if (path) path->push_back(w);
        return new DictNode(nextId++, w, k, m, c, ex, fav);
    }

    if (path) path->push_back(node->word);

    if (k < node->key)
    {
        node->left = insertRec(node->left, w, k, m, c, ex, fav, updated, path);
    }
    else if (k > node->key)
    {
        node->right = insertRec(node->right, w, k, m, c, ex, fav, updated, path);
    }
    else
    {
        // Duplicate word: update existing node rather than creating duplicate
        updated = true;
        node->word = w;
        node->meaning = m;
        if (!c.empty()) node->category = c;
        if (!ex.empty()) node->example = ex;
        if (fav) node->favorite = true;
    }
    return node;
}

bool DictBST::insertRecursive(const string& word, const string& meaning,
                              const string& category, const string& example,
                              bool& updated, vector<string>* path,
                              bool favorite, int forcedId)
{
    string w = trim(word);
    string m = trim(meaning);
    if (w.empty() || m.empty()) return false;
    string c = trim(category);
    if (c.empty()) c = "General English";
    string ex = trim(example);
    string k = toLower(w);

    if (path) path->clear();
    updated = false;

    int savedNext = nextId;
    if (forcedId > 0) nextId = forcedId;
    root = insertRec(root, w, k, m, c, ex, favorite, updated, path);
    if (forcedId > 0)
        nextId = std::max(savedNext, forcedId + 1);
    return true;
}

// ---------- 2. Iterative Insertion ----------

bool DictBST::insertIterative(const string& word, const string& meaning,
                              const string& category, const string& example,
                              bool& updated, vector<string>* path,
                              bool favorite, int forcedId)
{
    string w = trim(word);
    string m = trim(meaning);
    if (w.empty() || m.empty()) return false;
    string c = trim(category);
    if (c.empty()) c = "General English";
    string ex = trim(example);
    string k = toLower(w);

    if (path) path->clear();
    updated = false;

    int assignId = (forcedId > 0) ? forcedId : nextId;

    if (!root)
    {
        root = new DictNode(assignId, w, k, m, c, ex, favorite);
        if (path) path->push_back(w);
        nextId = std::max(nextId + (forcedId > 0 ? 0 : 1), assignId + 1);
        return true;
    }

    DictNode* cur = root;
    DictNode* parent = nullptr;
    while (cur)
    {
        if (path) path->push_back(cur->word);
        parent = cur;
        if (k < cur->key) cur = cur->left;
        else if (k > cur->key) cur = cur->right;
        else
        {
            updated = true;
            cur->word = w;
            cur->meaning = m;
            if (!c.empty()) cur->category = c;
            if (!ex.empty()) cur->example = ex;
            if (favorite) cur->favorite = true;
            return true;
        }
    }

    DictNode* node = new DictNode(assignId, w, k, m, c, ex, favorite);
    if (k < parent->key) parent->left = node;
    else parent->right = node;
    if (path) path->push_back(w);
    nextId = std::max(nextId + (forcedId > 0 ? 0 : 1), assignId + 1);
    return true;
}

// ---------- 3. Recursive Search ----------

const DictNode* DictBST::searchRec(const DictNode* node, const string& k,
                                   int& comparisons, vector<string>* path) const
{
    if (!node) return nullptr;
    comparisons++;
    if (path) path->push_back(node->word);

    if (k == node->key) return node;
    if (k < node->key) return searchRec(node->left, k, comparisons, path);
    return searchRec(node->right, k, comparisons, path);
}

bool DictBST::searchRecursive(const string& word, DictEntry& out,
                              int* comparisonsOut, vector<string>* path) const
{
    string k = toLower(trim(word));
    if (path) path->clear();
    int cmp = 0;
    const DictNode* found = k.empty() ? nullptr : searchRec(root, k, cmp, path);
    if (comparisonsOut) *comparisonsOut = cmp;
    totalComparisons += cmp;
    if (found)
    {
        successfulSearches++;
        out = toEntry(found);
        return true;
    }
    unsuccessfulSearches++;
    return false;
}

// ---------- 4. Iterative Search ----------

bool DictBST::searchIterative(const string& word, DictEntry& out,
                              int* comparisonsOut, vector<string>* path) const
{
    string k = toLower(trim(word));
    if (path) path->clear();
    int cmp = 0;
    const DictNode* cur = root;
    const DictNode* found = nullptr;

    if (!k.empty())
    {
        while (cur)
        {
            cmp++;
            if (path) path->push_back(cur->word);
            if (k == cur->key) { found = cur; break; }
            cur = (k < cur->key) ? cur->left : cur->right;
        }
    }

    if (comparisonsOut) *comparisonsOut = cmp;
    totalComparisons += cmp;
    if (found)
    {
        successfulSearches++;
        out = toEntry(found);
        return true;
    }
    unsuccessfulSearches++;
    return false;
}

bool DictBST::contains(const string& word, DictEntry* out) const
{
    string k = toLower(trim(word));
    if (k.empty()) return false;
    const DictNode* cur = root;
    while (cur)
    {
        if (k == cur->key)
        {
            if (out) *out = toEntry(cur);
            return true;
        }
        cur = (k < cur->key) ? cur->left : cur->right;
    }
    return false;
}

// ---------- 5. Deletion (all 3 cases) ----------

DictNode* DictBST::findMinNode(DictNode* node)
{
    while (node && node->left) node = node->left;
    return node;
}

DictNode* DictBST::removeRec(DictNode* node, const string& k, bool& removed, vector<string>* path)
{
    if (!node) return nullptr;
    if (path) path->push_back(node->word);

    if (k < node->key)
    {
        node->left = removeRec(node->left, k, removed, path);
        return node;
    }
    if (k > node->key)
    {
        node->right = removeRec(node->right, k, removed, path);
        return node;
    }

    removed = true;
    // Case 1: Leaf node
    if (!node->left && !node->right)
    {
        delete node;
        return nullptr;
    }
    // Case 2a: Only right child
    if (!node->left)
    {
        DictNode* r = node->right;
        delete node;
        return r;
    }
    // Case 2b: Only left child
    if (!node->right)
    {
        DictNode* l = node->left;
        delete node;
        return l;
    }
    // Case 3: Two children -> replace with inorder successor
    DictNode* succ = findMinNode(node->right);
    node->id = succ->id;
    node->word = succ->word;
    node->key = succ->key;
    node->meaning = succ->meaning;
    node->category = succ->category;
    node->example = succ->example;
    node->favorite = succ->favorite;
    bool ignored = false;
    node->right = removeRec(node->right, succ->key, ignored, nullptr);
    return node;
}

bool DictBST::remove(const string& word, vector<string>* path)
{
    string k = toLower(trim(word));
    if (k.empty()) return false;
    if (path) path->clear();
    bool removed = false;
    root = removeRec(root, k, removed, path);
    return removed;
}

// ---------- Updates & Favorites ----------

bool DictBST::updateDetails(const string& word, const string& meaning,
                            const string& category, const string& example)
{
    string k = toLower(trim(word));
    string m = trim(meaning);
    if (k.empty() || m.empty()) return false;

    DictNode* cur = root;
    while (cur)
    {
        if (k == cur->key)
        {
            cur->meaning = m;
            string c = trim(category);
            if (!c.empty()) cur->category = c;
            cur->example = trim(example);
            return true;
        }
        cur = (k < cur->key) ? cur->left : cur->right;
    }
    return false;
}

bool DictBST::setFavorite(const string& word, bool fav, bool& newState)
{
    string k = toLower(trim(word));
    DictNode* cur = root;
    while (cur)
    {
        if (k == cur->key)
        {
            cur->favorite = fav;
            newState = cur->favorite;
            return true;
        }
        cur = (k < cur->key) ? cur->left : cur->right;
    }
    return false;
}

// ---------- 6-9. Traversals ----------

void DictBST::inorderRec(const DictNode* node, vector<DictEntry>& out)
{
    if (!node) return;
    inorderRec(node->left, out);
    out.push_back(toEntry(node));
    inorderRec(node->right, out);
}

void DictBST::preorderRec(const DictNode* node, vector<DictEntry>& out)
{
    if (!node) return;
    out.push_back(toEntry(node));
    preorderRec(node->left, out);
    preorderRec(node->right, out);
}

void DictBST::postorderRec(const DictNode* node, vector<DictEntry>& out)
{
    if (!node) return;
    postorderRec(node->left, out);
    postorderRec(node->right, out);
    out.push_back(toEntry(node));
}

vector<DictEntry> DictBST::inorder() const
{
    vector<DictEntry> out;
    inorderRec(root, out);
    return out;
}

vector<DictEntry> DictBST::preorder() const
{
    vector<DictEntry> out;
    preorderRec(root, out);
    return out;
}

vector<DictEntry> DictBST::postorder() const
{
    vector<DictEntry> out;
    postorderRec(root, out);
    return out;
}

vector<DictEntry> DictBST::levelOrder() const
{
    vector<DictEntry> out;
    if (!root) return out;
    std::queue<const DictNode*> q;
    q.push(root);
    while (!q.empty())
    {
        const DictNode* cur = q.front();
        q.pop();
        out.push_back(toEntry(cur));
        if (cur->left) q.push(cur->left);
        if (cur->right) q.push(cur->right);
    }
    return out;
}

// ---------- 10-15. Structural queries ----------

bool DictBST::findMin(DictEntry& out) const
{
    if (!root) return false;
    const DictNode* cur = root;
    while (cur->left) cur = cur->left;
    out = toEntry(cur);
    return true;
}

bool DictBST::findMax(DictEntry& out) const
{
    if (!root) return false;
    const DictNode* cur = root;
    while (cur->right) cur = cur->right;
    out = toEntry(cur);
    return true;
}

int DictBST::heightOf(const DictNode* node)
{
    if (!node) return 0;
    return 1 + std::max(heightOf(node->left), heightOf(node->right));
}

int DictBST::countNodesOf(const DictNode* node)
{
    if (!node) return 0;
    return 1 + countNodesOf(node->left) + countNodesOf(node->right);
}

int DictBST::countLeavesOf(const DictNode* node)
{
    if (!node) return 0;
    if (!node->left && !node->right) return 1;
    return countLeavesOf(node->left) + countLeavesOf(node->right);
}

int DictBST::height() const { return heightOf(root); }
int DictBST::countNodes() const { return countNodesOf(root); }
int DictBST::countLeafNodes() const { return countLeavesOf(root); }

int DictBST::countInternalNodes() const
{
    int total = countNodes();
    int leaves = countLeafNodes();
    return total > leaves ? (total - leaves) : 0;
}

bool DictBST::balanceFactorOf(const string& word, int& bf) const
{
    string k = toLower(trim(word));
    const DictNode* cur = root;
    while (cur)
    {
        if (k == cur->key)
        {
            bf = heightOf(cur->left) - heightOf(cur->right);
            return true;
        }
        cur = (k < cur->key) ? cur->left : cur->right;
    }
    return false;
}

// ---------- 16-20. Ordered & tree-relationship queries ----------

bool DictBST::predecessorAndSuccessor(const string& word,
                                      bool& hasPred, DictEntry& pred,
                                      bool& hasSucc, DictEntry& succ) const
{
    hasPred = false;
    hasSucc = false;
    string k = toLower(trim(word));
    if (k.empty() || !root) return false;

    const DictNode* predNode = nullptr;
    const DictNode* succNode = nullptr;
    const DictNode* cur = root;
    bool found = false;

    while (cur)
    {
        if (k == cur->key)
        {
            found = true;
            if (cur->left)
            {
                const DictNode* p = cur->left;
                while (p->right) p = p->right;
                predNode = p;
            }
            if (cur->right)
            {
                const DictNode* s = cur->right;
                while (s->left) s = s->left;
                succNode = s;
            }
            break;
        }
        if (k < cur->key)
        {
            succNode = cur;
            cur = cur->left;
        }
        else
        {
            predNode = cur;
            cur = cur->right;
        }
    }

    if (predNode) { hasPred = true; pred = toEntry(predNode); }
    if (succNode) { hasSucc = true; succ = toEntry(succNode); }
    return found || hasPred || hasSucc;
}

bool DictBST::lowestCommonAncestor(const string& wordA, const string& wordB,
                                   DictEntry& lca) const
{
    string ka = toLower(trim(wordA));
    string kb = toLower(trim(wordB));
    if (ka.empty() || kb.empty()) return false;
    if (!contains(ka) || !contains(kb)) return false;

    const DictNode* cur = root;
    while (cur)
    {
        if (ka < cur->key && kb < cur->key) cur = cur->left;
        else if (ka > cur->key && kb > cur->key) cur = cur->right;
        else
        {
            lca = toEntry(cur);
            return true;
        }
    }
    return false;
}

void DictBST::kthRec(const DictNode* node, int& k, DictEntry& out, bool& found)
{
    if (!node || found) return;
    kthRec(node->left, k, out, found);
    if (found) return;
    if (--k == 0)
    {
        out = toEntry(node);
        found = true;
        return;
    }
    kthRec(node->right, k, out, found);
}

bool DictBST::kthSmallest(int k, DictEntry& out) const
{
    if (k <= 0) return false;
    bool found = false;
    kthRec(root, k, out, found);
    return found;
}

int DictBST::rankOf(const string& word) const
{
    string k = toLower(trim(word));
    if (k.empty()) return 0;
    vector<DictEntry> all = inorder();
    for (size_t i = 0; i < all.size(); i++)
    {
        if (all[i].key == k) return (int)i + 1;
    }
    return 0;
}

void DictBST::rangeRec(const DictNode* node, const string& low, const string& high,
                       vector<DictEntry>& out)
{
    if (!node) return;
    if (node->key > low) rangeRec(node->left, low, high, out);
    if (node->key >= low && node->key <= high) out.push_back(toEntry(node));
    if (node->key < high) rangeRec(node->right, low, high, out);
}

vector<DictEntry> DictBST::rangeSearch(const string& lowWord, const string& highWord) const
{
    vector<DictEntry> out;
    string low = toLower(trim(lowWord));
    string high = toLower(trim(highWord));
    if (low > high) std::swap(low, high);
    rangeRec(root, low, high, out);
    return out;
}

// ---------- Part 2: Intelligent Word Search ----------

void DictBST::prefixRec(const DictNode* node, const string& prefix, const string& unusedHigh,
                        vector<DictEntry>& out)
{
    (void)unusedHigh;
    if (!node) return;

    // Prune left if node->key is already strictly less than prefix
    if (node->key > prefix)
        prefixRec(node->left, prefix, unusedHigh, out);

    if (node->key.size() >= prefix.size() &&
        node->key.compare(0, prefix.size(), prefix) == 0)
    {
        out.push_back(toEntry(node));
    }

    // Prune right if node->key's prefix is already > prefix
    if (node->key.compare(0, std::min(node->key.size(), prefix.size()), prefix) <= 0)
        prefixRec(node->right, prefix, unusedHigh, out);
}

vector<DictEntry> DictBST::prefixSearch(const string& prefix) const
{
    vector<DictEntry> out;
    string p = toLower(trim(prefix));
    if (p.empty()) return out;
    prefixRec(root, p, "", out);
    return out;
}

vector<DictEntry> DictBST::suffixSearch(const string& suffix) const
{
    vector<DictEntry> out;
    string s = toLower(trim(suffix));
    if (s.empty()) return out;
    vector<DictEntry> all = inorder();
    for (size_t i = 0; i < all.size(); i++)
    {
        const string& k = all[i].key;
        if (k.size() >= s.size() && k.compare(k.size() - s.size(), s.size(), s) == 0)
            out.push_back(all[i]);
    }
    return out;
}

vector<DictSuggestion> DictBST::suggestWords(const string& query,
                                             int maxResults,
                                             int maxDistance) const
{
    vector<DictSuggestion> candidates;
    string q = toLower(trim(query));
    if (q.empty() || !root) return candidates;

    // Avoid suggesting words that are too dissimilar relative to query length
    int effectiveMax = std::min(maxDistance, std::max(1, (int)(q.size() + 1) / 2 + 1));

    vector<DictEntry> all = inorder();
    for (size_t i = 0; i < all.size(); i++)
    {
        int d = levenshtein(q, all[i].key);
        if (d <= effectiveMax)
        {
            DictSuggestion s;
            s.entry = all[i];
            s.distance = d;
            candidates.push_back(s);
        }
    }

    std::sort(candidates.begin(), candidates.end(),
              [&q](const DictSuggestion& a, const DictSuggestion& b) {
        if (a.distance != b.distance) return a.distance < b.distance;
        bool aSameFirst = !a.entry.key.empty() && a.entry.key[0] == q[0];
        bool bSameFirst = !b.entry.key.empty() && b.entry.key[0] == q[0];
        if (aSameFirst != bSameFirst) return aSameFirst > bSameFirst;
        int aLenDiff = std::abs((int)a.entry.key.size() - (int)q.size());
        int bLenDiff = std::abs((int)b.entry.key.size() - (int)q.size());
        if (aLenDiff != bLenDiff) return aLenDiff < bLenDiff;
        return a.entry.key < b.entry.key;
    });

    if ((int)candidates.size() > maxResults)
        candidates.resize((size_t)maxResults);
    return candidates;
}

vector<DictEntry> DictBST::searchByLength(int minLen, int maxLen) const
{
    vector<DictEntry> out;
    if (minLen > maxLen) std::swap(minLen, maxLen);
    vector<DictEntry> all = inorder();
    for (size_t i = 0; i < all.size(); i++)
    {
        int len = (int)all[i].word.size();
        if (len >= minLen && len <= maxLen)
            out.push_back(all[i]);
    }
    return out;
}

vector<DictEntry> DictBST::searchByCategory(const string& category) const
{
    vector<DictEntry> out;
    string cat = toLower(trim(category));
    if (cat.empty()) return out;
    vector<DictEntry> all = inorder();
    for (size_t i = 0; i < all.size(); i++)
    {
        if (toLower(all[i].category) == cat)
            out.push_back(all[i]);
    }
    return out;
}

vector<DictEntry> DictBST::favorites() const
{
    vector<DictEntry> out;
    vector<DictEntry> all = inorder();
    for (size_t i = 0; i < all.size(); i++)
        if (all[i].favorite) out.push_back(all[i]);
    return out;
}

vector<string> DictBST::categories() const
{
    vector<string> cats;
    vector<DictEntry> all = inorder();
    for (size_t i = 0; i < all.size(); i++)
    {
        bool seen = false;
        for (size_t j = 0; j < cats.size(); j++)
        {
            if (toLower(cats[j]) == toLower(all[i].category)) { seen = true; break; }
        }
        if (!seen && !all[i].category.empty()) cats.push_back(all[i].category);
    }
    std::sort(cats.begin(), cats.end());
    return cats;
}

// ---------- Parts 3 & 4: Visualization & Analytics ----------

void DictBST::collectTreeView(const DictNode* node, int level, vector<DictTreeNodeView>& out)
{
    if (!node) return;
    DictTreeNodeView v;
    v.id = node->id;
    v.word = node->word;
    v.category = node->category;
    v.height = heightOf(node);
    v.balanceFactor = heightOf(node->left) - heightOf(node->right);
    v.level = level;
    v.leftId = node->left ? node->left->id : 0;
    v.rightId = node->right ? node->right->id : 0;
    out.push_back(v);
    collectTreeView(node->left, level + 1, out);
    collectTreeView(node->right, level + 1, out);
}

vector<DictTreeNodeView> DictBST::treeView() const
{
    vector<DictTreeNodeView> out;
    collectTreeView(root, 0, out);
    return out;
}

void DictBST::depthStatsRec(const DictNode* node, int depth, int& minD, int& maxD, long long& sumD)
{
    if (!node) return;
    sumD += depth;
    if (depth > maxD) maxD = depth;
    if (!node->left && !node->right && depth < minD) minD = depth;
    depthStatsRec(node->left, depth + 1, minD, maxD, sumD);
    depthStatsRec(node->right, depth + 1, minD, maxD, sumD);
}

DictAnalytics DictBST::analytics() const
{
    DictAnalytics a;
    a.totalWords = countNodes();
    a.height = height();
    a.leafNodes = countLeafNodes();
    a.internalNodes = countInternalNodes();
    a.totalComparisons = totalComparisons;
    a.successfulSearches = successfulSearches;
    a.unsuccessfulSearches = unsuccessfulSearches;

    if (a.totalWords > 0)
    {
        int minD = a.totalWords + 1;
        int maxD = 0;
        long long sumD = 0;
        depthStatsRec(root, 0, minD, maxD, sumD);
        a.minDepth = minD;
        a.maxDepth = maxD;
        a.avgDepth = (double)sumD / a.totalWords;
    }
    return a;
}

vector<InsertionOrderStats> DictBST::runInsertionExperiment(int wordCount)
{
    if (wordCount < 10) wordCount = 10;
    if (wordCount > 1000) wordCount = 1000;

    // Build deterministic synthetic dictionary words word_0001 .. word_NNNN
    vector<string> sortedWords;
    sortedWords.reserve((size_t)wordCount);
    for (int i = 0; i < wordCount; i++)
    {
        char buf[16];
        std::snprintf(buf, sizeof buf, "word_%04d", i);
        sortedWords.push_back(buf);
    }

    vector<string> reverseWords = sortedWords;
    std::reverse(reverseWords.begin(), reverseWords.end());

    vector<string> randomWords = sortedWords;
    std::mt19937 rng(42);
    std::shuffle(randomWords.begin(), randomWords.end(), rng);

    struct Case { string name; const vector<string>* list; };
    vector<Case> cases = {
        { "Alphabetically Sorted", &sortedWords },
        { "Reverse Alphabetical",  &reverseWords },
        { "Randomized",            &randomWords }
    };

    vector<InsertionOrderStats> results;
    for (size_t c = 0; c < cases.size(); c++)
    {
        DictBST tree;
        bool updated = false;
        auto t0 = std::chrono::steady_clock::now();
        for (size_t i = 0; i < cases[c].list->size(); i++)
            tree.insertIterative((*cases[c].list)[i], "Benchmark meaning", "Benchmark", "", updated);
        auto t1 = std::chrono::steady_clock::now();

        long long totalCmp = 0;
        int maxCmp = 0;
        DictEntry out;
        auto s0 = std::chrono::steady_clock::now();
        for (size_t i = 0; i < sortedWords.size(); i++)
        {
            int cmp = 0;
            tree.searchIterative(sortedWords[i], out, &cmp);
            totalCmp += cmp;
            if (cmp > maxCmp) maxCmp = cmp;
        }
        auto s1 = std::chrono::steady_clock::now();

        InsertionOrderStats st;
        st.orderName = cases[c].name;
        st.count = wordCount;
        st.height = tree.height();
        st.avgComparisons = (double)totalCmp / wordCount;
        st.maxComparisons = maxCmp;
        st.insertTimeUs = std::chrono::duration<double, std::micro>(t1 - t0).count();
        st.searchTimeUs = std::chrono::duration<double, std::micro>(s1 - s0).count();
        results.push_back(st);
    }
    return results;
}
