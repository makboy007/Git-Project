#ifndef AVLTREE_H
#define AVLTREE_H

#include <string>

template <typename Key, typename Value>
class AVLTree {
private:
    struct Node {
        Key key;
        Value value;
        Node* left;
        Node* right;
        int height;

        Node(const Key& nodeKey, const Value& nodeValue)
            : key(nodeKey), value(nodeValue), left(nullptr),
              right(nullptr), height(1) {}
    };

    Node* root;
    int currentSize;

    int getHeight(Node* node) const {
        return node == nullptr ? 0 : node->height;
    }

    int maxValue(int first, int second) const {
        return first > second ? first : second;
    }

    int getBalance(Node* node) const {
        return node == nullptr ? 0 :
            getHeight(node->left) - getHeight(node->right);
    }

    Node* rotateRight(Node* node) {
        Node* leftChild = node->left;
        Node* middleSubtree = leftChild->right;

        leftChild->right = node;
        node->left = middleSubtree;

        node->height = 1 + maxValue(getHeight(node->left), getHeight(node->right));
        leftChild->height = 1 + maxValue(getHeight(leftChild->left),
                                         getHeight(leftChild->right));
        return leftChild;
    }

    Node* rotateLeft(Node* node) {
        Node* rightChild = node->right;
        Node* middleSubtree = rightChild->left;

        rightChild->left = node;
        node->right = middleSubtree;

        node->height = 1 + maxValue(getHeight(node->left), getHeight(node->right));
        rightChild->height = 1 + maxValue(getHeight(rightChild->left),
                                          getHeight(rightChild->right));
        return rightChild;
    }

    Node* insertHelper(Node* node, const Key& key,
                       const Value& value, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return new Node(key, value);
        }

        if (key < node->key) {
            node->left = insertHelper(node->left, key, value, inserted);
        }
        else if (node->key < key) {
            node->right = insertHelper(node->right, key, value, inserted);
        }
        else {
            return node;
        }

        node->height = 1 + maxValue(getHeight(node->left), getHeight(node->right));
        int balance = getBalance(node);

        // چهار حالت چرخش AVL
        if (balance > 1 && key < node->left->key) {
            return rotateRight(node);
        }
        if (balance < -1 && node->right->key < key) {
            return rotateLeft(node);
        }
        if (balance > 1 && node->left->key < key) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balance < -1 && key < node->right->key) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    Node* findMin(Node* node) const {
        while (node != nullptr && node->left != nullptr) {
            node = node->left;
        }
        return node;
    }

    Node* removeHelper(Node* node, const Key& key, bool& removed) {
        if (node == nullptr) {
            return nullptr;
        }

        if (key < node->key) {
            node->left = removeHelper(node->left, key, removed);
        }
        else if (node->key < key) {
            node->right = removeHelper(node->right, key, removed);
        }
        else {
            removed = true;

            if (node->left == nullptr || node->right == nullptr) {
                Node* child = node->left != nullptr ? node->left : node->right;
                delete node;
                return child;
            }

            Node* successor = findMin(node->right);
            node->key = successor->key;
            node->value = successor->value;

            bool ignored = false;
            node->right = removeHelper(node->right, successor->key, ignored);
        }

        node->height = 1 + maxValue(getHeight(node->left), getHeight(node->right));
        int balance = getBalance(node);

        if (balance > 1 && getBalance(node->left) >= 0) {
            return rotateRight(node);
        }
        if (balance > 1 && getBalance(node->left) < 0) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balance < -1 && getBalance(node->right) <= 0) {
            return rotateLeft(node);
        }
        if (balance < -1 && getBalance(node->right) > 0) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    void copyInOrderHelper(Node* node, Key* keys, Value* values,
                           int& index) const {
        if (node == nullptr) {
            return;
        }

        copyInOrderHelper(node->left, keys, values, index);

        if (keys != nullptr) {
            keys[index] = node->key;
        }
        if (values != nullptr) {
            values[index] = node->value;
        }
        ++index;

        copyInOrderHelper(node->right, keys, values, index);
    }

    void clearHelper(Node* node) {
        if (node == nullptr) {
            return;
        }
        clearHelper(node->left);
        clearHelper(node->right);
        delete node;
    }

public:
    AVLTree() : root(nullptr), currentSize(0) {}
    ~AVLTree() { clear(); }

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(const Key& key, const Value& value) {
        bool inserted = false;
        root = insertHelper(root, key, value, inserted);
        if (inserted) {
            ++currentSize;
        }
        return inserted;
    }

    bool update(const Key& key, const Value& value) {
        Node* current = root;
        while (current != nullptr) {
            if (!(key < current->key) && !(current->key < key)) {
                current->value = value;
                return true;
            }
            current = (key < current->key) ? current->left : current->right;
        }
        return false;
    }

    Value search(const Key& key) const {
        Node* current = root;
        while (current != nullptr) {
            if (!(key < current->key) && !(current->key < key)) {
                return current->value;
            }
            current = (key < current->key) ? current->left : current->right;
        }
        return Value();
    }

    bool contains(const Key& key) const {
        Node* current = root;
        while (current != nullptr) {
            if (!(key < current->key) && !(current->key < key)) {
                return true;
            }
            current = (key < current->key) ? current->left : current->right;
        }
        return false;
    }

    bool remove(const Key& key) {
        bool removed = false;
        root = removeHelper(root, key, removed);
        if (removed) {
            --currentSize;
        }
        return removed;
    }

    // هر دو آرایه اختیاری‌اند و در صورت ارسال باید حداقل size() خانه داشته باشند.
    // خروجی بر اساس ترتیب صعودی کلیدهاست.
    void copyInOrder(Key* keys, Value* values) const {
        int index = 0;
        copyInOrderHelper(root, keys, values, index);
    }

    int size() const { return currentSize; }
    bool isEmpty() const { return currentSize == 0; }

    void clear() {
        clearHelper(root);
        root = nullptr;
        currentSize = 0;
    }
};

#endif
