#ifndef DICT_MANAGER_H
#define DICT_MANAGER_H

#include "DictBST.h"
#include "DictAVL.h"

#include <string>
#include <vector>

struct SearchHistoryItem
{
    int id = 0;
    std::string query;
    std::string mode;
    bool found = false;
    std::string matchedWord;
    int comparisons = 0;
};

struct ImportReport
{
    int totalRows = 0;
    int inserted = 0;
    int updated = 0;
    int duplicates = 0;
    int invalid = 0;
    std::vector<std::string> errors;
};

struct DocWordStat
{
    std::string word;
    std::string key;
    int count = 0;
    bool recognized = false;
    std::string category;
    std::vector<std::string> suggestions;
};

struct CategoryCount
{
    std::string category;
    int uniqueWords = 0;
    int totalOccurrences = 0;
};

struct DocumentAnalysis
{
    int totalWords = 0;
    int uniqueWords = 0;
    int recognizedUnique = 0;
    int unrecognizedUnique = 0;
    int recognizedOccurrences = 0;
    int unrecognizedOccurrences = 0;
    std::vector<DocWordStat> frequencies;
    std::vector<DocWordStat> mostFrequent;
    std::vector<DocWordStat> rareWords;
    std::vector<DocWordStat> unrecognized;
    std::vector<CategoryCount> categories;
};

// Coordinates dictionary management, search history, import/export, backup,
// and document vocabulary analysis on top of DictBST (no hash tables).
class DictManager
{
private:
    DictBST bst;
    std::vector<SearchHistoryItem> history;
    std::vector<std::string> recentAdded;
    std::vector<std::string> recentSearched;
    int nextHistId = 1;

    void pushRecent(std::vector<std::string>& list, const std::string& item, size_t maxLen = 20);
    static std::vector<std::string> parseCsvLine(const std::string& line);
    static std::vector<std::string> parseTxtLine(const std::string& line);
    static std::string csvEscape(const std::string& s);
    static std::string backupEscape(const std::string& s);
    static std::string backupUnescape(const std::string& s);

public:
    DictBST& tree() { return bst; }
    const DictBST& tree() const { return bst; }

    // Management operations
    bool addWord(const std::string& word, const std::string& meaning,
                 const std::string& category, const std::string& example,
                 bool recursive, bool& updated, std::vector<std::string>* path = nullptr);
    bool searchWord(const std::string& word, bool recursive, DictEntry& out,
                    int& comparisons, std::vector<std::string>* path = nullptr);
    bool deleteWord(const std::string& word, std::vector<std::string>* path = nullptr);
    bool updateWord(const std::string& word, const std::string& meaning,
                    const std::string& category, const std::string& example);
    bool toggleFavorite(const std::string& word, bool& newState);

    void recordSearch(const std::string& query, const std::string& mode,
                      bool found, const std::string& matchedWord, int comparisons);
    void clearHistory();

    const std::vector<SearchHistoryItem>& searchHistory() const { return history; }
    const std::vector<std::string>& recentlyAdded() const { return recentAdded; }
    const std::vector<std::string>& recentlySearched() const { return recentSearched; }

    // Sample data
    int loadSampleDictionary();

    // Import / Export / Backup (Part 6)
    ImportReport importFromText(const std::string& content, const std::string& format,
                                bool updateDuplicates);
    std::string exportEntries(const std::vector<DictEntry>& entries,
                              const std::string& format) const;
    std::string exportBackup() const;
    ImportReport restoreBackup(const std::string& content, bool replaceExisting);

    // Persistence helpers
    bool saveBackupFile(const std::string& path) const;
    bool loadBackupFile(const std::string& path, ImportReport& report);

    // Document Vocabulary Analysis (Part 7)
    DocumentAnalysis analyzeDocument(const std::string& content) const;
    static std::string formatAnalysisReport(const DocumentAnalysis& analysis,
                                            const std::string& format);
};

#endif // DICT_MANAGER_H
