#include "CircularQueue.h"

bool CircularQueue::enqueue(const std::string& s) {
    if (isFull()) return false;
    items[(front + count) % CAPACITY] = s;
    ++count;
    return true;
}

bool CircularQueue::dequeue(std::string& out) {
    if (isEmpty()) return false;
    out = items[front];
    front = (front + 1) % CAPACITY;
    --count;
    return true;
}
