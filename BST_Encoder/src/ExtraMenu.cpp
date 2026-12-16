#include "ExtraMenu.h"
#include "AVLTree.h"
#include "Frequency.h"
#include <iostream>
using std::cout;
using std::string;

void extraMenu(EncoderDecoder& app, Session& s) {
    string choice, text, out, error;
    while (true) {
        cout << "\n1.Undo 2.Redo 3.Show history 4.Previous 5.Next 6.Delete record\n"
                "7.Add to queue 8.Process queue 9.Frequency 10.AVL vs BST 0.Back\nChoice: ";
        if (!std::getline(std::cin, choice) || choice == "0") return;
        if (choice == "1") cout << (s.undo.undo(app) ? "Undone.\n" : "Nothing to undo.\n");
        else if (choice == "2") cout << (s.undo.redo(app) ? "Redone.\n" : "Nothing to redo.\n");
        else if (choice >= "3" && choice <= "6" && choice.size() == 1) {
            if (choice == "4" && !s.history.previous()) cout << "No previous record.\n";
            if (choice == "5" && !s.history.next()) cout << "No next record.\n";
            if (choice == "6") cout << (s.history.removeCurrent() ? "Deleted.\n" : "History is empty.\n");
            const Record* cur = s.history.current();
            if (!cur) cout << "History is empty.\n";
            for (const Record& r : s.history.all())
                if (choice == "3" || r.id == cur->id)
                    cout << (r.id == cur->id ? "> " : "  ") << r.id << " | " << r.original
                         << " | " << r.encoded << " | " << r.decoded << "\n";
        }
        else if (choice == "7") {
            cout << "Message: ";
            std::getline(std::cin, text);
            if (text.empty()) cout << "Message cannot be empty.\n";
            else cout << (s.queue.enqueue(text) ? "Queued.\n" : "Queue is full (overflow).\n");
        }
        else if (choice == "8") {
            if (s.queue.isEmpty()) cout << "Queue is empty (underflow).\n";
            while (s.queue.dequeue(text)) {
                if (app.tryEncode(text, out, error)) {
                    s.history.add(text, out);
                    cout << text << " -> " << out << "\n";
                } else cout << text << " : " << error << "\n";
            }
        }
        else if (choice == "9") {
            cout << "Message: ";
            std::getline(std::cin, text);
            FrequencyAnalyzer f(text);
            for (int c = 0; c < 256; ++c)
                if (f.count(c)) cout << "'" << (char)c << "' : " << f.count(c) << "\n";
            cout << "Total: " << f.totalCharacters() << "\nMost: [" << f.mostFrequent()
                 << "]\nLeast: [" << f.leastFrequent() << "]\n";
        }
        else if (choice == "10") {
            Comparison c = compareTrees(app.originals());
            cout << "Keys: " << c.keys << "\n        height  worst  average  ns/search\n"
                 << "BST     " << c.bstHeight << "  " << c.bstWorst << "  " << c.bstAverage << "  " << c.bstNs
                 << "\nAVL     " << c.avlHeight << "  " << c.avlWorst << "  " << c.avlAverage << "  " << c.avlNs << "\n";
        }
        else cout << "Invalid choice.\n";
    }
}
