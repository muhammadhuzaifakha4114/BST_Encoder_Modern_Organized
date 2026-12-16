#include "DictApi.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>

using std::string;
using std::vector;

static string jStr(const string& s)
{
    string out;
    out.reserve(s.size() + 8);
    out += '"';
    for (size_t i = 0; i < s.size(); i++)
    {
        unsigned char c = (unsigned char)s[i];
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 32)
        {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            out += buf;
        }
        else out += (char)c;
    }
    out += '"';
    return out;
}

static string jResult(bool ok, const string& msg)
{
    return string("{\"ok\":") + (ok ? "true" : "false") + ",\"message\":" + jStr(msg) + "}";
}

static string param(const DictParams& p, const char* k)
{
    DictParams::const_iterator it = p.find(k);
    return it == p.end() ? string() : it->second;
}

static string jStrArray(const vector<string>& v)
{
    string out = "[";
    for (size_t i = 0; i < v.size(); i++)
        out += (i ? "," : "") + jStr(v[i]);
    return out + "]";
}

static string jEntry(const DictEntry& e)
{
    std::ostringstream out;
    out << "{\"id\":" << e.id
        << ",\"word\":" << jStr(e.word)
        << ",\"meaning\":" << jStr(e.meaning)
        << ",\"category\":" << jStr(e.category)
        << ",\"example\":" << jStr(e.example)
        << ",\"favorite\":" << (e.favorite ? "true" : "false") << "}";
    return out.str();
}

static string jEntries(const vector<DictEntry>& v)
{
    string out = "[";
    for (size_t i = 0; i < v.size(); i++)
        out += (i ? "," : "") + jEntry(v[i]);
    return out + "]";
}

static int nodeHeight(const DictNode* n)
{
    if (!n) return 0;
    return 1 + std::max(nodeHeight(n->left), nodeHeight(n->right));
}

static string jTreeNode(const DictNode* n, int level)
{
    if (!n) return "null";
    int lh = nodeHeight(n->left);
    int rh = nodeHeight(n->right);
    std::ostringstream out;
    out << "{\"id\":" << n->id
        << ",\"word\":" << jStr(n->word)
        << ",\"category\":" << jStr(n->category)
        << ",\"h\":" << (1 + std::max(lh, rh))
        << ",\"bf\":" << (lh - rh)
        << ",\"level\":" << level
        << ",\"l\":" << jTreeNode(n->left, level + 1)
        << ",\"r\":" << jTreeNode(n->right, level + 1) << "}";
    return out.str();
}

static string jImportReport(const ImportReport& rep, const string& msg)
{
    std::ostringstream out;
    out << "{\"ok\":true,\"message\":" << jStr(msg)
        << ",\"report\":{\"totalRows\":" << rep.totalRows
        << ",\"inserted\":" << rep.inserted
        << ",\"updated\":" << rep.updated
        << ",\"duplicates\":" << rep.duplicates
        << ",\"invalid\":" << rep.invalid
        << ",\"errors\":" << jStrArray(rep.errors) << "}}";
    return out.str();
}

static void maybePersist(const DictManager& mgr, bool autosave, const string& backupPath)
{
    if (autosave && !backupPath.empty())
        mgr.saveBackupFile(backupPath);
}

string handleDictRoute(DictManager& mgr, const string& method,
                       const string& path, const DictParams& p,
                       bool autosave, const string& backupPath,
                       int& status)
{
    status = 200;
    DictBST& bst = mgr.tree();

    if (method == "GET" && path == "/api/dict/state")
    {
        DictAnalytics a = bst.analytics();
        DictEntry mn, mx;
        bool hasMn = bst.findMin(mn);
        bool hasMx = bst.findMax(mx);

        std::ostringstream out;
        out << "{\"ok\":true"
            << ",\"count\":" << a.totalWords
            << ",\"height\":" << a.height
            << ",\"leafNodes\":" << a.leafNodes
            << ",\"internalNodes\":" << a.internalNodes
            << ",\"categories\":" << jStrArray(bst.categories())
            << ",\"favorites\":" << jEntries(bst.favorites())
            << ",\"recentAdded\":" << jStrArray(mgr.recentlyAdded())
            << ",\"recentSearched\":" << jStrArray(mgr.recentlySearched())
            << ",\"minWord\":" << (hasMn ? jStr(mn.word) : "null")
            << ",\"maxWord\":" << (hasMx ? jStr(mx.word) : "null")
            << ",\"history\":[";

        const vector<SearchHistoryItem>& hist = mgr.searchHistory();
        size_t hLim = std::min<size_t>(hist.size(), 50);
        for (size_t i = 0; i < hLim; i++)
        {
            out << (i ? "," : "") << "{\"id\":" << hist[i].id
                << ",\"query\":" << jStr(hist[i].query)
                << ",\"mode\":" << jStr(hist[i].mode)
                << ",\"found\":" << (hist[i].found ? "true" : "false")
                << ",\"matchedWord\":" << jStr(hist[i].matchedWord)
                << ",\"comparisons\":" << hist[i].comparisons << "}";
        }
        out << "]}";
        return out.str();
    }

    if (method == "GET" && path == "/api/dict/tree")
    {
        std::ostringstream out;
        out << "{\"ok\":true,\"count\":" << bst.countNodes()
            << ",\"height\":" << bst.height()
            << ",\"tree\":" << jTreeNode(bst.getRoot(), 0) << "}";
        return out.str();
    }

    if (method == "GET" && path == "/api/dict/traversals")
    {
        std::ostringstream out;
        out << "{\"ok\":true"
            << ",\"inorder\":" << jEntries(bst.inorder())
            << ",\"preorder\":" << jEntries(bst.preorder())
            << ",\"postorder\":" << jEntries(bst.postorder())
            << ",\"levelorder\":" << jEntries(bst.levelOrder()) << "}";
        return out.str();
    }

    if (method == "GET" && path == "/api/dict/analytics")
    {
        DictAnalytics a = bst.analytics();
        DictEntry mn, mx;
        bool hasMn = bst.findMin(mn);
        bool hasMx = bst.findMax(mx);

        std::ostringstream out;
        out << "{\"ok\":true,\"analytics\":{\"totalWords\":" << a.totalWords
            << ",\"height\":" << a.height
            << ",\"leafNodes\":" << a.leafNodes
            << ",\"internalNodes\":" << a.internalNodes
            << ",\"maxDepth\":" << a.maxDepth
            << ",\"minDepth\":" << a.minDepth
            << ",\"avgDepth\":" << a.avgDepth
            << ",\"totalComparisons\":" << a.totalComparisons
            << ",\"successfulSearches\":" << a.successfulSearches
            << ",\"unsuccessfulSearches\":" << a.unsuccessfulSearches
            << ",\"minWord\":" << (hasMn ? jStr(mn.word) : "null")
            << ",\"maxWord\":" << (hasMx ? jStr(mx.word) : "null") << "}}";
        return out.str();
    }

    if (method == "GET" && path == "/api/dict/compare-avl")
    {
        DictAVLComparison c = compareDictTrees(bst);
        std::ostringstream out;
        out << "{\"ok\":true,\"comparison\":{\"count\":" << c.count
            << ",\"bstHeight\":" << c.bstHeight
            << ",\"avlHeight\":" << c.avlHeight
            << ",\"bstAvgCmp\":" << c.bstAvgCmp
            << ",\"avlAvgCmp\":" << c.avlAvgCmp
            << ",\"bstMaxCmp\":" << c.bstMaxCmp
            << ",\"avlMaxCmp\":" << c.avlMaxCmp
            << ",\"bstInsertUs\":" << c.bstInsertUs
            << ",\"avlInsertUs\":" << c.avlInsertUs
            << ",\"bstSearchUs\":" << c.bstSearchUs
            << ",\"avlSearchUs\":" << c.avlSearchUs
            << ",\"llRotations\":" << c.llRotations
            << ",\"rrRotations\":" << c.rrRotations
            << ",\"lrRotations\":" << c.lrRotations
            << ",\"rlRotations\":" << c.rlRotations << "}}";
        return out.str();
    }

    if (method == "GET" && path == "/api/dict/backup")
    {
        std::ostringstream out;
        out << "{\"ok\":true,\"filename\":\"dictionary_backup.txt\""
            << ",\"count\":" << bst.countNodes()
            << ",\"content\":" << jStr(mgr.exportBackup()) << "}";
        return out.str();
    }

    if (method != "POST")
    {
        status = 404;
        return jResult(false, "Dictionary endpoint not found.");
    }

    if (path == "/api/dict/add")
    {
        string word = param(p, "word");
        string meaning = param(p, "meaning");
        string category = param(p, "category");
        string example = param(p, "example");
        bool recursive = param(p, "mode") != "iterative";

        bool updated = false;
        vector<string> visitPath;
        if (!mgr.addWord(word, meaning, category, example, recursive, updated, &visitPath))
            return jResult(false, "Word and meaning are required.");

        maybePersist(mgr, autosave, backupPath);
        DictEntry entry;
        bst.contains(word, &entry);

        std::ostringstream out;
        out << "{\"ok\":true,\"updated\":" << (updated ? "true" : "false")
            << ",\"message\":" << jStr(updated ? ("Updated existing word '" + entry.word + "'.") : ("Added '" + entry.word + "' to dictionary."))
            << ",\"entry\":" << jEntry(entry)
            << ",\"path\":" << jStrArray(visitPath) << "}";
        return out.str();
    }

    if (path == "/api/dict/update")
    {
        string word = param(p, "word");
        string meaning = param(p, "meaning");
        string category = param(p, "category");
        string example = param(p, "example");

        if (!mgr.updateWord(word, meaning, category, example))
            return jResult(false, "Could not update word (not found or empty meaning).");

        maybePersist(mgr, autosave, backupPath);
        DictEntry entry;
        bst.contains(word, &entry);
        return "{\"ok\":true,\"message\":" + jStr("Updated '" + entry.word + "'.") +
               ",\"entry\":" + jEntry(entry) + "}";
    }

    if (path == "/api/dict/delete")
    {
        string word = param(p, "word");
        vector<string> visitPath;
        if (!mgr.deleteWord(word, &visitPath))
            return jResult(false, "Word '" + word + "' not found in dictionary.");

        maybePersist(mgr, autosave, backupPath);
        return "{\"ok\":true,\"message\":" + jStr("Deleted '" + word + "'.") +
               ",\"path\":" + jStrArray(visitPath) + "}";
    }

    if (path == "/api/dict/favorite")
    {
        string word = param(p, "word");
        bool newState = false;
        if (!mgr.toggleFavorite(word, newState))
            return jResult(false, "Word not found.");
        maybePersist(mgr, autosave, backupPath);
        return string("{\"ok\":true,\"favorite\":") + (newState ? "true" : "false") +
               ",\"message\":" + jStr(newState ? "Added to favorites." : "Removed from favorites.") + "}";
    }

    if (path == "/api/dict/search")
    {
        string word = param(p, "word");
        bool recursive = param(p, "mode") != "iterative";
        if (DictBST::trim(word).empty())
            return jResult(false, "Enter a word to search.");

        DictEntry entry;
        int cmp = 0;
        vector<string> visitPath;
        bool found = mgr.searchWord(word, recursive, entry, cmp, &visitPath);

        bool hasPred = false, hasSucc = false;
        DictEntry pred, succ;
        bst.predecessorAndSuccessor(word, hasPred, pred, hasSucc, succ);

        int rank = found ? bst.rankOf(word) : 0;
        int bf = 0;
        if (found) bst.balanceFactorOf(word, bf);

        vector<DictSuggestion> sugs;
        if (!found) sugs = bst.suggestWords(word, 5, 3);

        std::ostringstream out;
        out << "{\"ok\":true,\"found\":" << (found ? "true" : "false")
            << ",\"comparisons\":" << cmp
            << ",\"path\":" << jStrArray(visitPath)
            << ",\"entry\":" << (found ? jEntry(entry) : "null")
            << ",\"rank\":" << rank
            << ",\"balanceFactor\":" << bf
            << ",\"hasPred\":" << (hasPred ? "true" : "false")
            << ",\"pred\":" << (hasPred ? jEntry(pred) : "null")
            << ",\"hasSucc\":" << (hasSucc ? "true" : "false")
            << ",\"succ\":" << (hasSucc ? jEntry(succ) : "null")
            << ",\"suggestions\":[";
        for (size_t i = 0; i < sugs.size(); i++)
            out << (i ? "," : "") << "{\"entry\":" << jEntry(sugs[i].entry) << ",\"distance\":" << sugs[i].distance << "}";
        out << "]}";
        return out.str();
    }

    if (path == "/api/dict/prefix")
    {
        string prefix = param(p, "prefix");
        vector<DictEntry> res = bst.prefixSearch(prefix);
        mgr.recordSearch(prefix, "prefix", !res.empty(), res.empty() ? "" : res[0].word, (int)res.size());
        return "{\"ok\":true,\"results\":" + jEntries(res) + "}";
    }

    if (path == "/api/dict/suffix")
    {
        string suffix = param(p, "suffix");
        vector<DictEntry> res = bst.suffixSearch(suffix);
        mgr.recordSearch(suffix, "suffix", !res.empty(), res.empty() ? "" : res[0].word, (int)res.size());
        return "{\"ok\":true,\"results\":" + jEntries(res) + "}";
    }

    if (path == "/api/dict/suggest")
    {
        string q = param(p, "query");
        int maxR = std::atoi(param(p, "max").c_str());
        int dist = std::atoi(param(p, "dist").c_str());
        if (maxR <= 0) maxR = 5;
        if (dist <= 0) dist = 3;
        vector<DictSuggestion> sugs = bst.suggestWords(q, maxR, dist);
        std::ostringstream out;
        out << "{\"ok\":true,\"suggestions\":[";
        for (size_t i = 0; i < sugs.size(); i++)
            out << (i ? "," : "") << "{\"entry\":" << jEntry(sugs[i].entry) << ",\"distance\":" << sugs[i].distance << "}";
        out << "]}";
        return out.str();
    }

    if (path == "/api/dict/length")
    {
        int mn = std::atoi(param(p, "min").c_str());
        int mx = std::atoi(param(p, "max").c_str());
        if (mn <= 0) mn = 1;
        if (mx <= 0) mx = mn;
        return "{\"ok\":true,\"results\":" + jEntries(bst.searchByLength(mn, mx)) + "}";
    }

    if (path == "/api/dict/category")
    {
        string cat = param(p, "category");
        return "{\"ok\":true,\"results\":" + jEntries(bst.searchByCategory(cat)) + "}";
    }

    if (path == "/api/dict/range")
    {
        string low = param(p, "low");
        string high = param(p, "high");
        if (DictBST::trim(low).empty() || DictBST::trim(high).empty())
            return jResult(false, "Enter both start and end alphabetical bounds.");
        return "{\"ok\":true,\"results\":" + jEntries(bst.rangeSearch(low, high)) + "}";
    }

    if (path == "/api/dict/kth")
    {
        int k = std::atoi(param(p, "k").c_str());
        DictEntry e;
        if (!bst.kthSmallest(k, e))
            return jResult(false, "k is out of range for the current dictionary.");
        return "{\"ok\":true,\"entry\":" + jEntry(e) + "}";
    }

    if (path == "/api/dict/lca")
    {
        string a = param(p, "a");
        string b = param(p, "b");
        DictEntry lca;
        if (!bst.lowestCommonAncestor(a, b, lca))
            return jResult(false, "Both words must exist in the dictionary to compute their LCA.");
        return "{\"ok\":true,\"lca\":" + jEntry(lca) + "}";
    }

    if (path == "/api/dict/experiment")
    {
        int count = std::atoi(param(p, "count").c_str());
        if (count <= 0) count = 300;
        vector<InsertionOrderStats> rows = DictBST::runInsertionExperiment(count);
        std::ostringstream out;
        out << "{\"ok\":true,\"rows\":[";
        for (size_t i = 0; i < rows.size(); i++)
        {
            out << (i ? "," : "")
                << "{\"orderName\":" << jStr(rows[i].orderName)
                << ",\"count\":" << rows[i].count
                << ",\"height\":" << rows[i].height
                << ",\"avgComparisons\":" << rows[i].avgComparisons
                << ",\"maxComparisons\":" << rows[i].maxComparisons
                << ",\"insertTimeUs\":" << rows[i].insertTimeUs
                << ",\"searchTimeUs\":" << rows[i].searchTimeUs << "}";
        }
        out << "]}";
        return out.str();
    }

    if (path == "/api/dict/import")
    {
        string text = param(p, "text");
        string fmt = param(p, "format");
        bool upd = param(p, "updateDuplicates") == "1";
        if (DictBST::trim(text).empty())
            return jResult(false, "Uploaded dictionary file is empty.");
        ImportReport rep = mgr.importFromText(text, fmt, upd);
        maybePersist(mgr, autosave, backupPath);
        std::ostringstream msg;
        msg << "Import finished: " << rep.inserted << " inserted, "
            << rep.updated << " updated, " << rep.duplicates << " duplicate(s), "
            << rep.invalid << " invalid.";
        return jImportReport(rep, msg.str());
    }

    if (path == "/api/dict/export")
    {
        string fmt = param(p, "format") == "csv" ? "csv" : "txt";
        string scope = param(p, "scope");
        string filter = param(p, "filter");

        vector<DictEntry> list;
        if (scope == "category" && !filter.empty())
            list = bst.searchByCategory(filter);
        else if (scope == "prefix" && !filter.empty())
            list = bst.prefixSearch(filter);
        else if (scope == "suffix" && !filter.empty())
            list = bst.suffixSearch(filter);
        else
            list = bst.inorder();

        string fname = "dictionary_" + (scope.empty() ? string("all") : scope) + "." + fmt;
        std::ostringstream out;
        out << "{\"ok\":true,\"filename\":" << jStr(fname)
            << ",\"count\":" << list.size()
            << ",\"content\":" << jStr(mgr.exportEntries(list, fmt)) << "}";
        return out.str();
    }

    if (path == "/api/dict/restore")
    {
        string text = param(p, "text");
        bool replace = param(p, "replace") != "0";
        if (DictBST::trim(text).empty())
            return jResult(false, "Backup file is empty.");
        ImportReport rep = mgr.restoreBackup(text, replace);
        maybePersist(mgr, autosave, backupPath);
        std::ostringstream msg;
        msg << "Restore complete: " << rep.inserted << " restored, "
            << rep.duplicates << " skipped (duplicate), " << rep.invalid << " invalid.";
        return jImportReport(rep, msg.str());
    }

    if (path == "/api/dict/analyze-doc")
    {
        string text = param(p, "text");
        if (DictBST::trim(text).empty())
            return jResult(false, "Document is empty.");

        DocumentAnalysis a = mgr.analyzeDocument(text);
        std::ostringstream out;
        out << "{\"ok\":true,\"analysis\":{"
            << "\"totalWords\":" << a.totalWords
            << ",\"uniqueWords\":" << a.uniqueWords
            << ",\"recognizedUnique\":" << a.recognizedUnique
            << ",\"unrecognizedUnique\":" << a.unrecognizedUnique
            << ",\"recognizedOccurrences\":" << a.recognizedOccurrences
            << ",\"unrecognizedOccurrences\":" << a.unrecognizedOccurrences
            << ",\"categories\":[";
        for (size_t i = 0; i < a.categories.size(); i++)
        {
            out << (i ? "," : "") << "{\"category\":" << jStr(a.categories[i].category)
                << ",\"uniqueWords\":" << a.categories[i].uniqueWords
                << ",\"totalOccurrences\":" << a.categories[i].totalOccurrences << "}";
        }
        auto emitDocStats = [&](const vector<DocWordStat>& list, size_t cap) {
            out << "[";
            size_t lim = std::min(list.size(), cap);
            for (size_t i = 0; i < lim; i++)
            {
                out << (i ? "," : "") << "{\"word\":" << jStr(list[i].word)
                    << ",\"count\":" << list[i].count
                    << ",\"recognized\":" << (list[i].recognized ? "true" : "false")
                    << ",\"category\":" << jStr(list[i].category)
                    << ",\"suggestions\":" << jStrArray(list[i].suggestions) << "}";
            }
            out << "]";
        };
        out << "],\"mostFrequent\":";
        emitDocStats(a.mostFrequent, 10);
        out << ",\"rareWords\":";
        emitDocStats(a.rareWords, 50);
        out << ",\"unrecognized\":";
        emitDocStats(a.unrecognized, 100);
        out << ",\"frequencies\":";
        emitDocStats(a.frequencies, 200);
        out << "},\"reportTxt\":" << jStr(DictManager::formatAnalysisReport(a, "txt"))
            << ",\"reportCsv\":" << jStr(DictManager::formatAnalysisReport(a, "csv")) << "}";
        return out.str();
    }

    if (path == "/api/dict/sample")
    {
        int n = mgr.loadSampleDictionary();
        maybePersist(mgr, autosave, backupPath);
        std::ostringstream msg;
        msg << "Loaded " << n << " sample dictionary words across 5 categories.";
        return "{\"ok\":true,\"count\":" + std::to_string(bst.countNodes()) + ",\"message\":" + jStr(msg.str()) + "}";
    }

    if (path == "/api/dict/clear")
    {
        bst.clear();
        maybePersist(mgr, autosave, backupPath);
        return jResult(true, "Dictionary cleared.");
    }

    if (path == "/api/dict/clear-history")
    {
        mgr.clearHistory();
        return jResult(true, "Dictionary search history cleared.");
    }

    status = 404;
    return jResult(false, "Dictionary endpoint not found.");
}
