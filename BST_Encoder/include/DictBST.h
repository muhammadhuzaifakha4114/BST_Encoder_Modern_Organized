#ifndef DICT_BST_H
#define DICT_BST_H

#include <string>
#include <vector>

struct DictEntry
{
    int id = 0;
    std::string word;
    std::string key;       // lowercase canonical key
    std::string meaning;
    std::string category;
    std::string example;
    bool favorite = false;
};

struct DictTreeNodeView
{
    int id = 0;
    std::string word;
    std::string category;
    int height = 1;
    int balanceFactor = 0;
    int level = 0;
    int leftId = 0;
    int rightId = 0;
};

struct DictSuggestion
{
    DictEntry entry;
    int distance = 0;
};

struct DictAnalytics
{
    int totalWords = 0;
    int height = 0;
    int leafNodes = 0;
    int internalNodes = 0;
    int maxDepth = 0;
    int minDepth = 0;
    double avgDepth = 0.0;
    long long totalComparisons = 0;
    long long successfulSearches = 0;
    long long unsuccessfulSearches = 0;
};

struct InsertionOrderStats
{
    std::string orderName;
    int count = 0;
    int height = 0;
    double avgComparisons = 0.0;
    int maxComparisons = 0;
    double insertTimeUs = 0.0;
    double searchTimeUs = 0.0;
};

struct DictNode
{
    int id;
    std::string word;
    std::string key;
    std::string meaning;
    std::string category;
    std::string example;
    bool favorite;
    DictNode* left;
    DictNode* right;

    DictNode(int nodeId, const std::string& w, const std::string& k,
             const std::string& m, const std::string& c, const std::string& ex,
             bool fav = false)
        : id(nodeId), word(w), key(k), meaning(m), category(c), example(ex),
          favorite(fav), left(nullptr), right(nullptr) {}
};

// Binary Search Tree for the Smart Dictionary (case-insensitive alphabetical ordering).
class DictBST
{
private:
    DictNode* root = nullptr;
    int nextId = 1;
    mutable long long totalComparisons = 0;
    mutable long long successfulSearches = 0;
    mutable long long unsuccessfulSearches = 0;

    static DictEntry toEntry(const DictNode* n);

    DictNode* insertRec(DictNode* node, const std::string& w, const std::string& k,
                        const std::string& m, const std::string& c, const std::string& ex,
                        bool fav, bool& updated, std::vector<std::string>* path);
    const DictNode* searchRec(const DictNode* node, const std::string& k,
                              int& comparisons, std::vector<std::string>* path) const;
    DictNode* removeRec(DictNode* node, const std::string& k, bool& removed,
                        std::vector<std::string>* path);
    static DictNode* findMinNode(DictNode* node);

    static void inorderRec(const DictNode* node, std::vector<DictEntry>& out);
    static void preorderRec(const DictNode* node, std::vector<DictEntry>& out);
    static void postorderRec(const DictNode* node, std::vector<DictEntry>& out);

    static int heightOf(const DictNode* node);
    static int countNodesOf(const DictNode* node);
    static int countLeavesOf(const DictNode* node);
    static void depthStatsRec(const DictNode* node, int depth, int& minD, int& maxD, long long& sumD);
    static void prefixRec(const DictNode* node, const std::string& low, const std::string& high,
                          std::vector<DictEntry>& out);
    static void rangeRec(const DictNode* node, const std::string& low, const std::string& high,
                         std::vector<DictEntry>& out);
    static void kthRec(const DictNode* node, int& k, DictEntry& out, bool& found);
    static void collectTreeView(const DictNode* node, int level, std::vector<DictTreeNodeView>& out);
    static void destroy(DictNode* node);

public:
    DictBST() = default;
    ~DictBST();
    DictBST(const DictBST&) = delete;
    DictBST& operator=(const DictBST&) = delete;

    static std::string toLower(const std::string& s);
    static std::string trim(const std::string& s);
    static int levenshtein(const std::string& a, const std::string& b);

    void clear();
    bool isEmpty() const { return root == nullptr; }
    int peekNextId() const { return nextId; }
    void setNextId(int id) { if (id > nextId) nextId = id; }

    // Insertion (1. Recursive, 2. Iterative)
    bool insertRecursive(const std::string& word, const std::string& meaning,
                         const std::string& category, const std::string& example,
                         bool& updated, std::vector<std::string>* path = nullptr,
                         bool favorite = false, int forcedId = 0);
    bool insertIterative(const std::string& word, const std::string& meaning,
                         const std::string& category, const std::string& example,
                         bool& updated, std::vector<std::string>* path = nullptr,
                         bool favorite = false, int forcedId = 0);

    // Searching (3. Recursive, 4. Iterative)
    bool searchRecursive(const std::string& word, DictEntry& out,
                         int* comparisons = nullptr,
                         std::vector<std::string>* path = nullptr) const;
    bool searchIterative(const std::string& word, DictEntry& out,
                         int* comparisons = nullptr,
                         std::vector<std::string>* path = nullptr) const;
    // Quiet lookup without incrementing search analytics counters (used by internal ops)
    bool contains(const std::string& word, DictEntry* out = nullptr) const;

    // 5. Deletion (all 3 cases)
    bool remove(const std::string& word, std::vector<std::string>* path = nullptr);

    // Updates & Favorites
    bool updateDetails(const std::string& word, const std::string& meaning,
                       const std::string& category, const std::string& example);
    bool setFavorite(const std::string& word, bool fav, bool& newState);

    // 6-9. Traversals
    std::vector<DictEntry> inorder() const;
    std::vector<DictEntry> preorder() const;
    std::vector<DictEntry> postorder() const;
    std::vector<DictEntry> levelOrder() const;

    // 10-15. Structural queries
    bool findMin(DictEntry& out) const;
    bool findMax(DictEntry& out) const;
    int height() const;
    int countNodes() const;
    int countLeafNodes() const;
    int countInternalNodes() const;
    bool balanceFactorOf(const std::string& word, int& bf) const;

    // 16-20. Ordered & tree-relationship queries
    bool predecessorAndSuccessor(const std::string& word,
                                 bool& hasPred, DictEntry& pred,
                                 bool& hasSucc, DictEntry& succ) const;
    bool lowestCommonAncestor(const std::string& wordA, const std::string& wordB,
                              DictEntry& lca) const;
    bool kthSmallest(int k, DictEntry& out) const;
    int rankOf(const std::string& word) const;
    std::vector<DictEntry> rangeSearch(const std::string& lowWord,
                                       const std::string& highWord) const;

    // Intelligent Word Search (Part 2)
    std::vector<DictEntry> prefixSearch(const std::string& prefix) const;
    std::vector<DictEntry> suffixSearch(const std::string& suffix) const;
    std::vector<DictSuggestion> suggestWords(const std::string& query,
                                             int maxResults = 5,
                                             int maxDistance = 3) const;
    std::vector<DictEntry> searchByLength(int minLen, int maxLen) const;
    std::vector<DictEntry> searchByCategory(const std::string& category) const;
    std::vector<DictEntry> favorites() const;
    std::vector<std::string> categories() const;

    // Visualization & Analytics (Parts 3 & 4)
    const DictNode* getRoot() const { return root; }
    std::vector<DictTreeNodeView> treeView() const;
    DictAnalytics analytics() const;
    void resetSearchStats();

    // Performance experiment (Part 3)
    static std::vector<InsertionOrderStats> runInsertionExperiment(int wordCount = 300);
};

#endif // DICT_BST_H
