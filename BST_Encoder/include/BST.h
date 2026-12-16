#ifndef BST_H
#define BST_H

#include "Node.h"

#include <utility>
#include <vector>

// Binary Search Tree storing (char key -> char value) pairs.
class BST
{
private:
    Node* root;

    // Recursive helpers
    bool  insertNode(Node*& current, char key, char value);
    bool  searchNode(Node* current, char key, char& value) const;
    Node* findMinimum(Node* current) const;
    bool  deleteNode(Node*& current, char key);

    void inorderNode(Node* current) const;
    void preorderNode(Node* current) const;
    void postorderNode(Node* current) const;

    void collectNode(Node* current, int order,
                     std::vector<std::pair<char, char> >& out) const;

    int  checkBalance(const Node* current, bool& balanced) const;
    int  sizeNode(const Node* current) const;

    void destroyTree(Node* current);

public:
    BST();
    ~BST();

    // Prevent unsafe copying of a pointer-owning tree
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    bool insert(char key, char value);
    bool search(char key, char& value) const;
    bool remove(char key);
    bool isEmpty() const;

    void inorder() const;
    void preorder() const;
    void postorder() const;

    // Used by the web interface (no console output).
    // order: 0 = inorder, 1 = preorder, 2 = postorder
    std::vector<std::pair<char, char> > toVector(int order) const;
    const Node* getRoot() const { return root; }

    void clear();

    // Search that records every key visited on the way (root first).
    // The path is also filled when the key is not found (it ends where
    // the search fell off the tree).
    bool searchPath(char key, char& value, std::vector<char>& path) const;

    // Statistics
    int  height() const;       // empty tree = 0, single node = 1
    int  size() const;         // number of nodes
    bool isBalanced() const;   // AVL rule: subtree heights differ by <= 1 everywhere
};

#endif // BST_H
