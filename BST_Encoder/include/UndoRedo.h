#ifndef UNDO_REDO_H
#define UNDO_REDO_H
#include <string>
#include "EncoderDecoder.h"

// Linked stack of mapping snapshots (LIFO).
class SnapshotStack {
    struct Item { std::string data; Item* next; };
    Item* top = nullptr;
    int count = 0;
public:
    SnapshotStack() = default;
    SnapshotStack(const SnapshotStack&) = delete;
    SnapshotStack& operator=(const SnapshotStack&) = delete;
    ~SnapshotStack() { clear(); }
    void push(const std::string& s);
    bool pop(std::string& out);      // false on underflow
    void clear();
    int size() const { return count; }
};

class UndoManager {
    SnapshotStack undoStack, redoStack;
    bool step(SnapshotStack& from, SnapshotStack& to, EncoderDecoder& app);
public:
    // Call after any operation; saves 'before' only if mappings changed.
    void record(const std::string& before, const EncoderDecoder& app);
    bool undo(EncoderDecoder& app) { return step(undoStack, redoStack, app); }
    bool redo(EncoderDecoder& app) { return step(redoStack, undoStack, app); }
    int undoCount() const { return undoStack.size(); }
    int redoCount() const { return redoStack.size(); }
};
#endif
