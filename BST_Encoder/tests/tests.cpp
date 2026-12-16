#include <iostream>
#include "AVLTree.h"
#include "DictManager.h"
#include "ExtraMenu.h"
#include "Frequency.h"

static int failed = 0;
#define CHECK(name, cond) do { bool ok = (cond); failed += !ok; std::cout << (ok ? "PASS " : "FAIL ") << name << "\n"; } while (0)

int main() {
    EncoderDecoder app; Session s; std::string err, code, back, x; int visited; char v;
    CHECK("empty undo/redo", !s.undo.undo(app) && !s.undo.redo(app));
    for (int i = 0; i < 26; i++) { std::string b = app.exportText(); app.tryAdd('A' + i, '!' + i, err); s.undo.record(b, app); }
    CHECK("duplicates rejected", !app.tryAdd('A', '~', err) && !app.tryAdd('~', '!', err));
    CHECK("round trip", app.tryEncode("HELLO", code, err) && app.tryDecode(code, back, err) && back == "HELLO");
    CHECK("invalid input", !app.tryEncode("hello", x, err));
    std::string b = app.exportText(); app.tryDelete('A', err); s.undo.record(b, app);
    CHECK("undo delete", s.undo.undo(app) && app.lookup('A', v) && v == '!');
    CHECK("redo delete", s.undo.redo(app) && !app.lookup('A', v));
    Comparison c = compareTrees(app.originals());
    CHECK("AVL shorter than skewed BST", c.avlHeight == 5 && c.bstHeight == 25);
    AVLTree t; for (int k = 'z'; k >= 'a'; k--) t.insert(k, k);
    CHECK("AVL search", t.search('q', v, visited) && v == 'q' && !t.search('!', v, visited));
    CircularQueue q;
    CHECK("queue underflow", !q.dequeue(x));
    for (int i = 0; i < 10; i++) q.enqueue(std::to_string(i));
    CHECK("queue overflow", q.isFull() && !q.enqueue("x"));
    q.dequeue(x); q.enqueue("wrap");
    CHECK("FIFO with wraparound", x == "0" && q.at(0) == "1" && q.at(9) == "wrap");
    MessageHistory h; h.add("A", "1"); h.add("B", "2"); h.add("C", "3");
    CHECK("history navigation", !h.next() && h.previous() && h.current()->original == "B");
    CHECK("delete middle record", h.removeCurrent() && h.all().size() == 2 && h.current()->original == "C");
    h.addDecoded("1", "A");
    CHECK("decoded stored", h.current()->decoded == "A");
    FrequencyAnalyzer f("aaab c");
    CHECK("frequency", f.totalCharacters() == 6 && f.mostFrequent() == "a" && f.leastFrequent() == " bc");

    // File encode/decode tests
    EncoderDecoder fapp;
    CHECK("file fails without mappings", !fapp.tryEncodeFile("HELLO", code, err));
    CHECK("file generate full set", fapp.generate("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .,!?;:'\"-()", true, 7, 42, true, err));
    const std::string beforeMaps = fapp.exportText();
    const std::string multiPara = "First paragraph line 1.\r\nFirst paragraph line 2!\n\nSecond paragraph: 12345, 'quoted' (ok)?";
    int lines = 0;
    CHECK("file multi-paragraph encode", fapp.tryEncodeFile(multiPara, code, err, &lines) && lines == 4 && code != multiPara);
    CHECK("file multi-paragraph decode round-trip", fapp.tryDecodeFile(code, back, err, &lines) && lines == 4 && back == multiPara);
    CHECK("file empty rejected", !fapp.tryEncodeFile("", code, err) && !fapp.tryDecodeFile("", back, err));
    CHECK("file missing mapping reports line/pos", !fapp.tryEncodeFile("Hello\nWorld@", code, err) && err.find("line 2") != std::string::npos);
    CHECK("file invalid byte rejected", !fapp.tryEncodeFile(std::string("AB\0CD", 5), code, err));
    char badSym = '~';
    for (int c = 33; c <= 126; c++) { if (!fapp.encodeds().search((char)c, v)) { badSym = (char)c; break; } }
    std::string validCoded; fapp.tryEncodeFile("Hello\nWorld", validCoded, err);
    CHECK("file decode unknown symbol rejected", !fapp.tryDecodeFile(validCoded + badSym, back, err) && err.find("unknown encoded symbol") != std::string::npos);
    CHECK("mappings unchanged after file ops", fapp.exportText() == beforeMaps);

    // Smart Dictionary tests (Part 12)
    DictBST dbst;
    DictEntry de;
    int cmp = 0;
    CHECK("dict empty tree", dbst.isEmpty() && dbst.countNodes() == 0 && dbst.height() == 0 && !dbst.findMin(de) && !dbst.findMax(de));

    bool updated = false;
    CHECK("dict single-node insert", dbst.insertRecursive("Mango", "Tropical fruit", "General English", "Sweet mango", updated) && !updated);
    CHECK("dict single-node metrics", dbst.countNodes() == 1 && dbst.height() == 1 && dbst.countLeafNodes() == 1 && dbst.countInternalNodes() == 0);

    CHECK("dict duplicate updates instead of duplicating", dbst.insertIterative("mango", "Updated fruit", "Science", "", updated) && updated && dbst.countNodes() == 1);
    CHECK("dict case-insensitive search", dbst.searchRecursive("MANGO", de, &cmp) && de.meaning == "Updated fruit" && cmp == 1);
    CHECK("dict missing word search", !dbst.searchIterative("Apple", de, &cmp));

    // Build multi-node tree for traversals, deletions, prefix/suffix, pred/succ, kth, range, LCA
    dbst.clear();
    const char* words[] = {"Mango", "Apple", "Zebra", "Banana", "Avocado", "Computing", "Compiler", "Computer", "Compilation", "Running"};
    for (const char* w : words)
        dbst.insertRecursive(w, std::string("Def of ") + w, "Computer Science", "", updated);
    CHECK("dict multi-node count", dbst.countNodes() == 10);

    std::vector<DictEntry> ino = dbst.inorder();
    CHECK("dict alphabetical inorder", ino.size() == 10 && ino.front().word == "Apple" && ino.back().word == "Zebra");
    CHECK("dict level-order uses queue", dbst.levelOrder().size() == 10 && dbst.levelOrder().front().word == "Mango");

    bool hasP = false, hasS = false;
    DictEntry predE, succE, lcaE;
    CHECK("dict pred and succ", dbst.predecessorAndSuccessor("Banana", hasP, predE, hasS, succE) && hasP && predE.word == "Avocado" && hasS && succE.word == "Compilation");
    CHECK("dict kth smallest", dbst.kthSmallest(1, de) && de.word == "Apple" && dbst.kthSmallest(10, de) && de.word == "Zebra" && !dbst.kthSmallest(11, de));
    CHECK("dict rank", dbst.rankOf("Apple") == 1 && dbst.rankOf("Zebra") == 10 && dbst.rankOf("Missing") == 0);
    CHECK("dict LCA", dbst.lowestCommonAncestor("Apple", "Banana", lcaE) && lcaE.word == "Apple");
    CHECK("dict range search", dbst.rangeSearch("b", "d").size() == 5); // Banana, Compilation, Compiler, Computer, Computing
    CHECK("dict prefix search comp", dbst.prefixSearch("comp").size() == 4);
    CHECK("dict suffix search ing", dbst.suffixSearch("ing").size() == 2); // Computing, Running
    CHECK("dict edit distance", DictBST::levenshtein("compuer", "computer") == 1 && dbst.suggestWords("compuer", 5, 3).front().entry.word == "Computer");

    // Deletion cases: leaf, 1-child, 2-children
    CHECK("dict delete leaf (Avocado)", dbst.remove("Avocado") && !dbst.contains("Avocado"));
    CHECK("dict delete 1-child (Apple)", dbst.remove("Apple") && !dbst.contains("Apple") && dbst.contains("Banana"));
    CHECK("dict delete 2-children (Mango root)", dbst.remove("Mango") && !dbst.contains("Mango") && dbst.countNodes() == 7);

    // Performance experiment: sorted vs reverse vs random
    std::vector<InsertionOrderStats> exp = DictBST::runInsertionExperiment(100);
    CHECK("dict insertion experiment", exp.size() == 3 && exp[0].height == 100 && exp[1].height == 100 && exp[2].height < exp[0].height);

    // AVL rotations (LL, RR, LR, RL) + comparison
    DictAVL avl;
    auto mkE = [](const std::string& w) { DictEntry e; e.word = w; e.meaning = "m"; e.category = "c"; return e; };
    avl.insert(mkE("c")); avl.insert(mkE("b")); avl.insert(mkE("a")); // LL
    avl.insert(mkE("d")); avl.insert(mkE("e"));                       // RR
    avl.insert(mkE("g")); avl.insert(mkE("f"));                       // RL
    avl.insert(mkE("0")); avl.insert(mkE("1"));                       // LR
    CHECK("dict AVL rotations LL/RR/LR/RL", avl.llRotations() >= 1 && avl.rrRotations() >= 1 && avl.rlRotations() >= 1 && avl.lrRotations() >= 1 && avl.height() <= 4);
    CHECK("dict AVL search and delete", avl.search("f", de, &cmp) && avl.remove("c") && !avl.search("c", de, &cmp));
    DictAVLComparison cmpRes = compareDictTrees(dbst);
    CHECK("dict AVL vs BST comparison", cmpRes.count == 7 && cmpRes.avlHeight <= cmpRes.bstHeight);

    // Import, Export, Backup, Restore, and Document Vocabulary Analysis
    DictManager mgr;
    ImportReport imp = mgr.importFromText("Word,Meaning,Category,Example\nAlgorithm,Step-by-step procedure,Computer Science,Ex\nAlgorithm,Dup,Computer Science,\nBadRowOnlyOneCol\n", "csv", false);
    CHECK("dict CSV import validation & dup detection", imp.inserted == 1 && imp.duplicates == 1 && imp.invalid == 1);
    std::string csvOut = mgr.exportEntries(mgr.tree().inorder(), "csv");
    CHECK("dict CSV export", csvOut.find("Algorithm") != std::string::npos);

    std::string bkp = mgr.exportBackup();
    mgr.tree().clear();
    ImportReport rst = mgr.restoreBackup(bkp, true);
    CHECK("dict backup & restore", rst.inserted == 1 && mgr.tree().contains("Algorithm"));
    ImportReport rstDup = mgr.restoreBackup(bkp, false);
    CHECK("dict restore merge avoids duplicates", rstDup.inserted == 0 && rstDup.duplicates == 1 && mgr.tree().countNodes() == 1);

    DocumentAnalysis doc = mgr.analyzeDocument("An algorithm uses another algorithm, plus unknownword.");
    CHECK("dict document analysis", doc.totalWords == 7 && doc.uniqueWords == 6 && doc.recognizedUnique == 1 && doc.unrecognizedUnique == 5);

    std::cout << failed << " failed\n";
    return failed != 0;
}
