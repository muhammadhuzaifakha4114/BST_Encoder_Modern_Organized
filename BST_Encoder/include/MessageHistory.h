#ifndef MESSAGE_HISTORY_H
#define MESSAGE_HISTORY_H
#include <string>
#include <vector>

struct Record { int id; std::string original, encoded, decoded; };

// Doubly linked list with a cursor for previous/next browsing.
class MessageHistory {
    struct Item { Record rec; Item* prev; Item* next; };
    Item *head = nullptr, *tail = nullptr, *cursor = nullptr;
    int nextId = 1;
public:
    MessageHistory() = default;
    MessageHistory(const MessageHistory&) = delete;
    MessageHistory& operator=(const MessageHistory&) = delete;
    ~MessageHistory();
    void add(const std::string& original, const std::string& encoded);
    void addDecoded(const std::string& encoded, const std::string& decoded);
    bool previous();
    bool next();
    bool removeCurrent();
    const Record* current() const { return cursor ? &cursor->rec : nullptr; }
    std::vector<Record> all() const;
};
#endif
