#ifndef NODE_H
#define NODE_H

// A single node of the Binary Search Tree.
// Stores a key/value pair of characters and links to two children.
class Node
{
public:
    char key;
    char value;

    Node* left;
    Node* right;

    Node(char k, char v)
        : key(k), value(v), left(nullptr), right(nullptr)
    {
    }
};

#endif // NODE_H
