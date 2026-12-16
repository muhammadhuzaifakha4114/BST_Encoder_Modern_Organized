#include "MessageHistory.h"

MessageHistory::~MessageHistory() { while (removeCurrent()) {} }

void MessageHistory::add(const std::string& original, const std::string& encoded) {
    Item* item = new Item{{nextId++, original, encoded, ""}, tail, nullptr};
    if (tail) tail->next = item; else head = item;
    tail = cursor = item;
}

// Completes a matching record, otherwise creates a new one.
void MessageHistory::addDecoded(const std::string& encoded, const std::string& decoded) {
    for (Item* p = tail; p; p = p->prev)
        if (p->rec.encoded == encoded) { p->rec.decoded = decoded; cursor = p; return; }
    add("", encoded);
    tail->rec.decoded = decoded;
}

bool MessageHistory::previous() {
    if (!cursor || !cursor->prev) return false;
    cursor = cursor->prev;
    return true;
}

bool MessageHistory::next() {
    if (!cursor || !cursor->next) return false;
    cursor = cursor->next;
    return true;
}

bool MessageHistory::removeCurrent() {
    if (!cursor) return false;
    Item* old = cursor;
    if (old->prev) old->prev->next = old->next; else head = old->next;
    if (old->next) old->next->prev = old->prev; else tail = old->prev;
    cursor = old->next ? old->next : old->prev;
    delete old;
    return true;
}

std::vector<Record> MessageHistory::all() const {
    std::vector<Record> out;
    for (Item* p = head; p; p = p->next) out.push_back(p->rec);
    return out;
}
