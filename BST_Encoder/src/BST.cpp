#include "BST.h"

#include <iostream>

using std::cout;
using std::endl;

// ---------- Constructor / Destructor ----------

BST::BST() : root(nullptr)
{
}

BST::~BST()
{
    destroyTree(root);
}

// ---------- Private helpers ----------

bool BST::insertNode(Node*& current, char key, char value)
{
    if (current == nullptr)
    {
        current = new Node(key, value);
        return true;
    }

    if (key < current->key)
        return insertNode(current->left, key, value);

    if (key > current->key)
        return insertNode(current->right, key, value);

    return false; // duplicate key
}

bool BST::searchNode(Node* current, char key, char& value) const
{
    if (current == nullptr)
        return false;

    if (key == current->key)
    {
        value = current->value;
        return true;
    }

    if (key < current->key)
        return searchNode(current->left, key, value);

    return searchNode(current->right, key, value);
}

Node* BST::findMinimum(Node* current) const
{
    while (current != nullptr && current->left != nullptr)
        current = current->left;

    return current;
}

bool BST::deleteNode(Node*& current, char key)
{
    if (current == nullptr)
        return false;

    if (key < current->key)
        return deleteNode(current->left, key);

    if (key > current->key)
        return deleteNode(current->right, key);

    // Case 1: No child
    if (current->left == nullptr && current->right == nullptr)
    {
        delete current;
        current = nullptr;
    }
    // Case 2: Only right child
    else if (current->left == nullptr)
    {
        Node* temp = current;
        current = current->right;
        delete temp;
    }
    // Case 3: Only left child
    else if (current->right == nullptr)
    {
        Node* temp = current;
        current = current->left;
        delete temp;
    }
    // Case 4: Two children
    else
    {
        Node* successor = findMinimum(current->right);

        current->key   = successor->key;
        current->value = successor->value;

        deleteNode(current->right, successor->key);
    }

    return true;
}

void BST::inorderNode(Node* current) const
{
    if (current == nullptr)
        return;

    inorderNode(current->left);
    cout << current->key << " -> " << current->value << endl;
    inorderNode(current->right);
}

void BST::preorderNode(Node* current) const
{
    if (current == nullptr)
        return;

    cout << current->key << " -> " << current->value << endl;
    preorderNode(current->left);
    preorderNode(current->right);
}

void BST::postorderNode(Node* current) const
{
    if (current == nullptr)
        return;

    postorderNode(current->left);
    postorderNode(current->right);
    cout << current->key << " -> " << current->value << endl;
}

void BST::destroyTree(Node* current)
{
    if (current == nullptr)
        return;

    destroyTree(current->left);
    destroyTree(current->right);
    delete current;
}

// ---------- Public interface ----------

bool BST::insert(char key, char value)
{
    return insertNode(root, key, value);
}

bool BST::search(char key, char& value) const
{
    return searchNode(root, key, value);
}

bool BST::remove(char key)
{
    return deleteNode(root, key);
}

bool BST::isEmpty() const
{
    return root == nullptr;
}

void BST::inorder() const
{
    if (isEmpty())
    {
        cout << "Tree is empty.\n";
        return;
    }
    inorderNode(root);
}

void BST::preorder() const
{
    if (isEmpty())
    {
        cout << "Tree is empty.\n";
        return;
    }
    preorderNode(root);
}

void BST::postorder() const
{
    if (isEmpty())
    {
        cout << "Tree is empty.\n";
        return;
    }
    postorderNode(root);
}

void BST::collectNode(Node* current, int order,
                      std::vector<std::pair<char, char> >& out) const
{
    if (current == nullptr)
        return;

    if (order == 1)
        out.push_back(std::make_pair(current->key, current->value));

    collectNode(current->left, order, out);

    if (order == 0)
        out.push_back(std::make_pair(current->key, current->value));

    collectNode(current->right, order, out);

    if (order == 2)
        out.push_back(std::make_pair(current->key, current->value));
}

std::vector<std::pair<char, char> > BST::toVector(int order) const
{
    std::vector<std::pair<char, char> > out;
    collectNode(root, order, out);
    return out;
}

void BST::clear()
{
    destroyTree(root);
    root = nullptr;
}

bool BST::searchPath(char key, char& value, std::vector<char>& path) const
{
    const Node* current = root;

    while (current != nullptr)
    {
        path.push_back(current->key);

        if (key == current->key)
        {
            value = current->value;
            return true;
        }

        current = (key < current->key) ? current->left : current->right;
    }

    return false;
}

// Returns the height of the subtree; sets balanced=false if any node is skewed.
int BST::checkBalance(const Node* current, bool& balanced) const
{
    if (current == nullptr)
        return 0;

    int left  = checkBalance(current->left, balanced);
    int right = checkBalance(current->right, balanced);

    if (left - right > 1 || right - left > 1)
        balanced = false;

    return 1 + (left > right ? left : right);
}

int BST::sizeNode(const Node* current) const
{
    if (current == nullptr)
        return 0;

    return 1 + sizeNode(current->left) + sizeNode(current->right);
}

int BST::height() const
{
    bool ignored = true;
    return checkBalance(root, ignored);
}

int BST::size() const
{
    return sizeNode(root);
}

bool BST::isBalanced() const
{
    bool balanced = true;
    checkBalance(root, balanced);
    return balanced;
}
