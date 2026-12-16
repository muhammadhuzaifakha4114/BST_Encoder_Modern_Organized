#include "DictManager.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

using std::string;
using std::vector;

void DictManager::pushRecent(vector<string>& list, const string& item, size_t maxLen)
{
    string trimmed = DictBST::trim(item);
    if (trimmed.empty()) return;
    string low = DictBST::toLower(trimmed);
    for (size_t i = 0; i < list.size(); i++)
    {
        if (DictBST::toLower(list[i]) == low)
        {
            list.erase(list.begin() + (long)i);
            break;
        }
    }
    list.insert(list.begin(), trimmed);
    if (list.size() > maxLen) list.resize(maxLen);
}

bool DictManager::addWord(const string& word, const string& meaning,
                          const string& category, const string& example,
                          bool recursive, bool& updated, vector<string>* path)
{
    bool ok = recursive
        ? bst.insertRecursive(word, meaning, category, example, updated, path)
        : bst.insertIterative(word, meaning, category, example, updated, path);
    if (ok) pushRecent(recentAdded, word);
    return ok;
}

bool DictManager::searchWord(const string& word, bool recursive, DictEntry& out,
                             int& comparisons, vector<string>* path)
{
    comparisons = 0;
    bool found = recursive
        ? bst.searchRecursive(word, out, &comparisons, path)
        : bst.searchIterative(word, out, &comparisons, path);
    recordSearch(word, recursive ? "recursive" : "iterative",
                 found, found ? out.word : "", comparisons);
    return found;
}

bool DictManager::deleteWord(const string& word, vector<string>* path)
{
    return bst.remove(word, path);
}

bool DictManager::updateWord(const string& word, const string& meaning,
                             const string& category, const string& example)
{
    return bst.updateDetails(word, meaning, category, example);
}

bool DictManager::toggleFavorite(const string& word, bool& newState)
{
    DictEntry e;
    if (!bst.contains(word, &e)) return false;
    return bst.setFavorite(word, !e.favorite, newState);
}

void DictManager::recordSearch(const string& query, const string& mode,
                               bool found, const string& matchedWord, int comparisons)
{
    string q = DictBST::trim(query);
    if (q.empty()) return;
    SearchHistoryItem item;
    item.id = nextHistId++;
    item.query = q;
    item.mode = mode;
    item.found = found;
    item.matchedWord = matchedWord;
    item.comparisons = comparisons;
    history.insert(history.begin(), item);
    if (history.size() > 100) history.resize(100);
    pushRecent(recentSearched, q);
}

void DictManager::clearHistory()
{
    history.clear();
    recentSearched.clear();
    nextHistId = 1;
}

int DictManager::loadSampleDictionary()
{
    struct SampleRow { const char* w; const char* m; const char* c; const char* ex; };
    static const SampleRow ROWS[] = {
        {"Algorithm", "A finite step-by-step procedure for solving a problem or performing a computation.", "Computer Science", "Binary search is an efficient searching algorithm."},
        {"Array", "A contiguous collection of elements identified by index.", "Programming", "Store the daily scores in an integer array."},
        {"AVL", "A self-balancing binary search tree where subtree heights differ by at most one.", "Computer Science", "An AVL tree guarantees logarithmic lookup time."},
        {"Binary", "A base-2 number system using only digits 0 and 1.", "Computer Science", "Computers represent instructions in binary."},
        {"Calculus", "The mathematical study of continuous change, derivatives, and integrals.", "Mathematics", "Calculus models velocity and acceleration."},
        {"Compilation", "The process of translating source code into machine-executable instructions.", "Programming", "Compilation caught a syntax error before execution."},
        {"Compiler", "A program that translates high-level source code into machine code.", "Programming", "The C++ compiler optimized the loop automatically."},
        {"Computation", "The execution of mathematical or logical operations by a computer.", "Computer Science", "Parallel computation speeds up matrix multiplication."},
        {"Computer", "An electronic device that stores, retrieves, and processes data.", "Computer Science", "Every modern computer relies on fast memory."},
        {"Computing", "The use and study of computers to process information.", "Computer Science", "Cloud computing provides on-demand servers."},
        {"Derivative", "The instantaneous rate of change of a function with respect to a variable.", "Mathematics", "The derivative of x squared is 2x."},
        {"Dictionary", "A structured collection of words paired with their meanings and metadata.", "General English", "Look up unfamiliar terminology in the dictionary."},
        {"Encoding", "Converting characters or data into a specific coded representation.", "Computer Science", "BST encoding maps each letter to a symbol."},
        {"Encryption", "Transforming readable data into ciphertext to protect confidentiality.", "Computer Science", "HTTPS uses encryption to secure web traffic."},
        {"Entropy", "A measure of disorder, randomness, or information uncertainty in a system.", "Science", "Thermodynamics states that entropy tends to increase."},
        {"Equation", "A mathematical statement asserting that two expressions are equal.", "Mathematics", "Solve the linear equation for x."},
        {"Evolution", "The gradual change in inherited traits of biological populations over generations.", "Science", "Natural selection drives biological evolution."},
        {"Function", "A reusable block of code or a mathematical relation mapping inputs to outputs.", "Programming", "Keep each C++ function focused on one task."},
        {"Gravity", "A fundamental force of attraction between objects with mass.", "Science", "Gravity keeps planets in orbit around the sun."},
        {"Hypothesis", "A testable explanation proposed as a starting point for investigation.", "Science", "The experiment confirmed the scientist's hypothesis."},
        {"Iteration", "The repetition of a process or block of instructions.", "Programming", "Use iteration to traverse the linked list."},
        {"Language", "A structured system of communication using symbols, words, or syntax.", "General English", "C++ is a statically typed programming language."},
        {"Learning", "The acquisition of knowledge or skills through study or experience.", "General English", "Machine learning finds patterns in data."},
        {"Logarithm", "The inverse operation to exponentiation, indicating the power a base must be raised to.", "Mathematics", "Balanced trees search in logarithm time."},
        {"Matrix", "A rectangular array of numbers arranged in rows and columns.", "Mathematics", "Multiply the transformation matrix by the vector."},
        {"Molecule", "Two or more atoms chemically bonded together.", "Science", "A water molecule consists of hydrogen and oxygen."},
        {"Pointer", "A variable that stores the memory address of another variable or object.", "Programming", "Each BST node holds a left and right child pointer."},
        {"Quantum", "The smallest discrete unit of any physical property or energy.", "Science", "Quantum mechanics describes atomic-scale physics."},
        {"Queue", "A first-in, first-out linear data structure.", "Computer Science", "Level-order traversal uses a queue."},
        {"Recursion", "A technique where a function calls itself on smaller subproblems.", "Programming", "Tree traversals are naturally expressed with recursion."},
        {"Running", "Executing a program or moving rapidly on foot.", "General English", "The web server is running on port 8080."},
        {"Searching", "Locating a target value within a data structure.", "Computer Science", "BST searching compares keys at each level."},
        {"Sorting", "Arranging elements in a defined order such as alphabetical or numerical.", "Computer Science", "Inorder traversal yields sorting in alphabetical order."},
        {"Syntax", "The set of rules that defines valid combinations of symbols in a language.", "Programming", "Check your C++ syntax for missing semicolons."},
        {"Tree", "A hierarchical data structure consisting of connected nodes with a single root.", "Computer Science", "A binary search tree orders keys left to right."},
        {"Variable", "A named storage location in memory or a symbol representing a value.", "Programming", "Initialize every variable before reading it."}
    };

    int addedOrUpdated = 0;
    // Insert in shuffled-like middle-out order so initial sample tree is nicely balanced
    const int n = (int)(sizeof(ROWS) / sizeof(ROWS[0]));
    vector<int> order;
    struct Range { int lo, hi; };
    vector<Range> stack;
    stack.push_back({0, n - 1});
    while (!stack.empty())
    {
        Range r = stack.back();
        stack.pop_back();
        if (r.lo > r.hi) continue;
        int mid = (r.lo + r.hi) / 2;
        order.push_back(mid);
        stack.push_back({mid + 1, r.hi});
        stack.push_back({r.lo, mid - 1});
    }

    for (size_t i = 0; i < order.size(); i++)
    {
        const SampleRow& r = ROWS[order[i]];
        bool updated = false;
        if (bst.insertRecursive(r.w, r.m, r.c, r.ex, updated))
        {
            addedOrUpdated++;
            pushRecent(recentAdded, r.w);
        }
    }
    return addedOrUpdated;
}

// ---------- Part 6: Import / Export / Backup ----------

vector<string> DictManager::parseCsvLine(const string& line)
{
    vector<string> fields;
    string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); i++)
    {
        char c = line[i];
        if (inQuotes)
        {
            if (c == '"')
            {
                if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; i++; }
                else inQuotes = false;
            }
            else cur += c;
        }
        else
        {
            if (c == '"') inQuotes = true;
            else if (c == ',') { fields.push_back(DictBST::trim(cur)); cur.clear(); }
            else cur += c;
        }
    }
    fields.push_back(DictBST::trim(cur));
    return fields;
}

vector<string> DictManager::parseTxtLine(const string& line)
{
    char delim = (line.find('|') != string::npos) ? '|' : '\t';
    vector<string> fields;
    std::istringstream ss(line);
    string item;
    while (std::getline(ss, item, delim))
        fields.push_back(DictBST::trim(item));
    return fields;
}

ImportReport DictManager::importFromText(const string& content, const string& format,
                                         bool updateDuplicates)
{
    ImportReport rep;
    const bool isCsv = (DictBST::toLower(format) == "csv");

    std::istringstream in(content);
    string line;
    int lineNo = 0;

    while (std::getline(in, line))
    {
        lineNo++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        string trimmed = DictBST::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        vector<string> cols = isCsv ? parseCsvLine(trimmed) : parseTxtLine(trimmed);

        // Skip header row if present
        if (rep.totalRows == 0 && cols.size() >= 2 &&
            DictBST::toLower(cols[0]) == "word" &&
            (DictBST::toLower(cols[1]) == "meaning" || DictBST::toLower(cols[1]) == "definition"))
        {
            continue;
        }

        rep.totalRows++;
        if (cols.size() < 2 || cols[0].empty() || cols[1].empty())
        {
            rep.invalid++;
            std::ostringstream err;
            err << "Line " << lineNo << ": expected at least word and meaning.";
            rep.errors.push_back(err.str());
            continue;
        }

        const string& word = cols[0];
        const string& meaning = cols[1];
        string category = (cols.size() >= 3 && !cols[2].empty()) ? cols[2] : "General English";
        string example  = (cols.size() >= 4) ? cols[3] : "";

        bool exists = bst.contains(word);
        if (exists && !updateDuplicates)
        {
            rep.duplicates++;
            std::ostringstream err;
            err << "Line " << lineNo << ": duplicate word '" << word << "' skipped.";
            rep.errors.push_back(err.str());
            continue;
        }

        bool updated = false;
        if (bst.insertIterative(word, meaning, category, example, updated))
        {
            if (updated) rep.updated++;
            else
            {
                rep.inserted++;
                pushRecent(recentAdded, word);
            }
        }
        else
        {
            rep.invalid++;
            std::ostringstream err;
            err << "Line " << lineNo << ": invalid record for '" << word << "'.";
            rep.errors.push_back(err.str());
        }
    }
    return rep;
}

string DictManager::csvEscape(const string& s)
{
    bool needsQuote = false;
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == ',' || s[i] == '"' || s[i] == '\n' || s[i] == '\r')
        {
            needsQuote = true;
            break;
        }
    }
    if (!needsQuote) return s;
    string out = "\"";
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == '"') out += "\"\"";
        else out += s[i];
    }
    return out + "\"";
}

string DictManager::exportEntries(const vector<DictEntry>& entries, const string& format) const
{
    const bool isCsv = (DictBST::toLower(format) == "csv");
    std::ostringstream out;
    if (isCsv)
    {
        out << "Word,Meaning,Category,Example,Favorite\n";
        for (size_t i = 0; i < entries.size(); i++)
        {
            out << csvEscape(entries[i].word) << ","
                << csvEscape(entries[i].meaning) << ","
                << csvEscape(entries[i].category) << ","
                << csvEscape(entries[i].example) << ","
                << (entries[i].favorite ? "1" : "0") << "\n";
        }
    }
    else
    {
        out << "# word | meaning | category | example\n";
        for (size_t i = 0; i < entries.size(); i++)
        {
            out << entries[i].word << " | "
                << entries[i].meaning << " | "
                << entries[i].category << " | "
                << entries[i].example << "\n";
        }
    }
    return out.str();
}

string DictManager::backupEscape(const string& s)
{
    string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++)
    {
        char c = s[i];
        if (c == '\\') out += "\\\\";
        else if (c == '|') out += "\\p";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

string DictManager::backupUnescape(const string& s)
{
    string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == '\\' && i + 1 < s.size())
        {
            char nxt = s[i + 1];
            if (nxt == '\\') { out += '\\'; i++; }
            else if (nxt == 'p') { out += '|'; i++; }
            else if (nxt == 'n') { out += '\n'; i++; }
            else if (nxt == 'r') { out += '\r'; i++; }
            else out += s[i];
        }
        else out += s[i];
    }
    return out;
}

string DictManager::exportBackup() const
{
    std::ostringstream out;
    out << "# BST_DICTIONARY_BACKUP_V1\n";
    // Export in preorder so restoring reproduces the exact BST structure
    vector<DictEntry> pre = bst.preorder();
    for (size_t i = 0; i < pre.size(); i++)
    {
        out << pre[i].id << "|"
            << backupEscape(pre[i].word) << "|"
            << backupEscape(pre[i].meaning) << "|"
            << backupEscape(pre[i].category) << "|"
            << backupEscape(pre[i].example) << "|"
            << (pre[i].favorite ? 1 : 0) << "\n";
    }
    return out.str();
}

ImportReport DictManager::restoreBackup(const string& content, bool replaceExisting)
{
    ImportReport rep;
    std::istringstream in(content);
    string line;
    int lineNo = 0;
    bool hasHeader = false;

    vector<DictEntry> parsed;
    while (std::getline(in, line))
    {
        lineNo++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        string trimmed = DictBST::trim(line);
        if (trimmed.empty()) continue;
        if (trimmed == "# BST_DICTIONARY_BACKUP_V1") { hasHeader = true; continue; }
        if (trimmed[0] == '#') continue;

        rep.totalRows++;
        vector<string> parts;
        std::istringstream ss(line);
        string tok;
        while (std::getline(ss, tok, '|')) parts.push_back(tok);
        if (!line.empty() && line.back() == '|') parts.push_back("");

        if (parts.size() < 6)
        {
            rep.invalid++;
            std::ostringstream err;
            err << "Line " << lineNo << ": malformed backup record.";
            rep.errors.push_back(err.str());
            continue;
        }

        DictEntry e;
        e.id = std::atoi(parts[0].c_str());
        e.word = DictBST::trim(backupUnescape(parts[1]));
        e.meaning = DictBST::trim(backupUnescape(parts[2]));
        e.category = DictBST::trim(backupUnescape(parts[3]));
        e.example = DictBST::trim(backupUnescape(parts[4]));
        e.favorite = (std::atoi(parts[5].c_str()) != 0);

        if (e.word.empty() || e.meaning.empty())
        {
            rep.invalid++;
            std::ostringstream err;
            err << "Line " << lineNo << ": empty word or meaning.";
            rep.errors.push_back(err.str());
            continue;
        }
        parsed.push_back(e);
    }

    if (!hasHeader && parsed.empty())
    {
        rep.invalid++;
        rep.errors.push_back("Invalid backup file: missing # BST_DICTIONARY_BACKUP_V1 header.");
        return rep;
    }

    if (replaceExisting)
        bst.clear();

    for (size_t i = 0; i < parsed.size(); i++)
    {
        const DictEntry& e = parsed[i];
        if (bst.contains(e.word))
        {
            rep.duplicates++;
            continue;
        }
        bool updated = false;
        if (bst.insertIterative(e.word, e.meaning, e.category, e.example,
                                updated, nullptr, e.favorite, replaceExisting ? e.id : 0))
        {
            rep.inserted++;
        }
    }
    return rep;
}

bool DictManager::saveBackupFile(const string& path) const
{
    std::ofstream f(path.c_str());
    if (!f) return false;
    f << exportBackup();
    return f.good();
}

bool DictManager::loadBackupFile(const string& path, ImportReport& report)
{
    std::ifstream f(path.c_str());
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    report = restoreBackup(ss.str(), true);
    return true;
}

// ---------- Part 7: Document Vocabulary Analysis (BST-based, no hash tables) ----------

namespace {
struct DocFreqNode
{
    string key;
    string sampleWord;
    int count;
    DocFreqNode* left;
    DocFreqNode* right;

    DocFreqNode(const string& k, const string& w)
        : key(k), sampleWord(w), count(1), left(nullptr), right(nullptr) {}
};

void insertDocWord(DocFreqNode*& node, const string& k, const string& w, bool& isNew)
{
    if (!node)
    {
        node = new DocFreqNode(k, w);
        isNew = true;
        return;
    }
    if (k < node->key) insertDocWord(node->left, k, w, isNew);
    else if (k > node->key) insertDocWord(node->right, k, w, isNew);
    else
    {
        node->count++;
        isNew = false;
    }
}

void collectDocWords(const DocFreqNode* node, vector<DocWordStat>& out)
{
    if (!node) return;
    collectDocWords(node->left, out);
    DocWordStat st;
    st.key = node->key;
    st.word = node->sampleWord;
    st.count = node->count;
    out.push_back(st);
    collectDocWords(node->right, out);
}

void destroyDocTree(DocFreqNode* node)
{
    if (!node) return;
    destroyDocTree(node->left);
    destroyDocTree(node->right);
    delete node;
}
} // namespace

DocumentAnalysis DictManager::analyzeDocument(const string& content) const
{
    DocumentAnalysis res;
    DocFreqNode* docRoot = nullptr;

    string token;
    auto flushToken = [&]() {
        while (!token.empty() && (token.front() == '\'' || token.front() == '-'))
            token.erase(token.begin());
        while (!token.empty() && (token.back() == '\'' || token.back() == '-'))
            token.pop_back();
        if (token.empty()) return;

        res.totalWords++;
        bool isNew = false;
        insertDocWord(docRoot, DictBST::toLower(token), token, isNew);
        if (isNew) res.uniqueWords++;
        token.clear();
    };

    for (size_t i = 0; i < content.size(); i++)
    {
        unsigned char c = (unsigned char)content[i];
        if (std::isalpha(c) || c == '\'' || c == '-')
            token += (char)c;
        else
            flushToken();
    }
    flushToken();

    vector<DocWordStat> allStats;
    collectDocWords(docRoot, allStats);
    destroyDocTree(docRoot);

    for (size_t i = 0; i < allStats.size(); i++)
    {
        DocWordStat& st = allStats[i];
        DictEntry dictEntry;
        if (bst.contains(st.key, &dictEntry))
        {
            st.recognized = true;
            st.word = dictEntry.word;
            st.category = dictEntry.category;
            res.recognizedUnique++;
            res.recognizedOccurrences += st.count;

            bool catFound = false;
            for (size_t c = 0; c < res.categories.size(); c++)
            {
                if (DictBST::toLower(res.categories[c].category) == DictBST::toLower(dictEntry.category))
                {
                    res.categories[c].uniqueWords++;
                    res.categories[c].totalOccurrences += st.count;
                    catFound = true;
                    break;
                }
            }
            if (!catFound)
            {
                CategoryCount cc;
                cc.category = dictEntry.category;
                cc.uniqueWords = 1;
                cc.totalOccurrences = st.count;
                res.categories.push_back(cc);
            }
        }
        else
        {
            st.recognized = false;
            res.unrecognizedUnique++;
            res.unrecognizedOccurrences += st.count;
            vector<DictSuggestion> sug = bst.suggestWords(st.key, 3, 3);
            for (size_t s = 0; s < sug.size(); s++)
                st.suggestions.push_back(sug[s].entry.word);
            res.unrecognized.push_back(st);
        }

        if (st.count == 1)
            res.rareWords.push_back(st);
    }

    // Sort frequencies descending by count, then alphabetically
    std::sort(allStats.begin(), allStats.end(), [](const DocWordStat& a, const DocWordStat& b) {
        if (a.count != b.count) return a.count > b.count;
        return a.key < b.key;
    });
    res.frequencies = allStats;

    for (size_t i = 0; i < allStats.size() && i < 10; i++)
        res.mostFrequent.push_back(allStats[i]);

    std::sort(res.categories.begin(), res.categories.end(), [](const CategoryCount& a, const CategoryCount& b) {
        if (a.totalOccurrences != b.totalOccurrences) return a.totalOccurrences > b.totalOccurrences;
        return a.category < b.category;
    });

    return res;
}

string DictManager::formatAnalysisReport(const DocumentAnalysis& a, const string& format)
{
    const bool isCsv = (DictBST::toLower(format) == "csv");
    std::ostringstream out;
    if (isCsv)
    {
        out << "Word,Count,Recognized,Category,Suggestions\n";
        for (size_t i = 0; i < a.frequencies.size(); i++)
        {
            const DocWordStat& w = a.frequencies[i];
            out << csvEscape(w.word) << "," << w.count << ","
                << (w.recognized ? "Yes" : "No") << ","
                << csvEscape(w.category) << ",";
            string sugs;
            for (size_t j = 0; j < w.suggestions.size(); j++)
                sugs += (j ? "; " : "") + w.suggestions[j];
            out << csvEscape(sugs) << "\n";
        }
        return out.str();
    }

    out << "=== DOCUMENT VOCABULARY ANALYSIS REPORT ===\n"
        << "Total words:              " << a.totalWords << "\n"
        << "Unique words:             " << a.uniqueWords << "\n"
        << "Recognized unique words:  " << a.recognizedUnique << " (" << a.recognizedOccurrences << " occurrences)\n"
        << "Unrecognized unique:      " << a.unrecognizedUnique << " (" << a.unrecognizedOccurrences << " occurrences)\n\n";

    out << "--- Category Distribution ---\n";
    for (size_t i = 0; i < a.categories.size(); i++)
        out << a.categories[i].category << ": " << a.categories[i].uniqueWords
            << " unique (" << a.categories[i].totalOccurrences << " total)\n";

    out << "\n--- Most Frequent Words ---\n";
    for (size_t i = 0; i < a.mostFrequent.size(); i++)
        out << a.mostFrequent[i].word << " : " << a.mostFrequent[i].count << "\n";

    out << "\n--- Unrecognized Words & Suggestions ---\n";
    for (size_t i = 0; i < a.unrecognized.size(); i++)
    {
        out << a.unrecognized[i].word << " (x" << a.unrecognized[i].count << ")";
        if (!a.unrecognized[i].suggestions.empty())
        {
            out << " -> suggestions: ";
            for (size_t j = 0; j < a.unrecognized[i].suggestions.size(); j++)
                out << (j ? ", " : "") << a.unrecognized[i].suggestions[j];
        }
        out << "\n";
    }
    return out.str();
}
