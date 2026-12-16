#include "UndoRedo.h"

void SnapshotStack::push(const std::string& s) { top = new Item{s, top}; ++count; }

bool SnapshotStack::pop(std::string& out) {
    if (!top) return false;
    Item* old = top;
    out = old->data;
    top = old->next;
    delete old;
    --count;
    return true;
}

void SnapshotStack::clear() { std::string s; while (pop(s)) {} }

void UndoManager::record(const std::string& before, const EncoderDecoder& app) {
    if (before == app.exportText()) return;
    undoStack.push(before);
    redoStack.clear();               // a new change invalidates redo
}

bool UndoManager::step(SnapshotStack& from, SnapshotStack& to, EncoderDecoder& app) {
    std::string snapshot, error;
    if (!from.pop(snapshot)) return false;
    to.push(app.exportText());
    int n = 0;
    return app.importText(snapshot, n, error);
}
