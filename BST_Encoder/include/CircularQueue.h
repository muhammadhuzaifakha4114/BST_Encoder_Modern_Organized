#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H
#include <string>

// Fixed-capacity FIFO queue on a circular array.
class CircularQueue {
public:
    static const int CAPACITY = 10;
    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == CAPACITY; }
    int size() const { return count; }
    bool enqueue(const std::string& s);   // false on overflow
    bool dequeue(std::string& out);       // false on underflow
    std::string at(int i) const { return items[(front + i) % CAPACITY]; }
private:
    std::string items[CAPACITY];
    int front = 0, count = 0;
};
#endif
