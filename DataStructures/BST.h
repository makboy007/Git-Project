#ifndef BST_H
#define BST_H

#include <string>
template <typename Key, typename Value>
class BST {
private:
    struct Node {
        Key key;
        Value value;
        Node* left;
        Node* right;

        Node(const Key& nodeKey, const Value& nodeValue)
            : key(nodeKey), value(nodeValue), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int currentSize;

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

            if (node->left == nullptr) {
                Node* rightChild = node->right;
                delete node;
                return rightChild;
            }

            if (node->right == nullptr) {
                Node* leftChild = node->left;
                delete node;
                return leftChild;
            }

            Node* successor = findMin(node->right);
            node->key = successor->key;
            node->value = successor->value;

            bool ignored = false;
            node->right = removeHelper(node->right, successor->key, ignored);
        }

        return node;
    }

    void copyInOrderHelper(Node* node, Value* output, int& index) const {
        if (node == nullptr) {
            return;
        }
        copyInOrderHelper(node->left, output, index);
        if (output != nullptr) {
            output[index] = node->value;
        }
        ++index;
        copyInOrderHelper(node->right, output, index);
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
    BST() : root(nullptr), currentSize(0) {}
    ~BST() { clear(); }

    // برای جلوگیری از کپی سطحی و آزادسازی دوباره گره‌ها
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    // کلید تکراری پذیرفته نمی‌شود.
    bool insert(const Key& key, const Value& value) {
        bool inserted = false;
        root = insertHelper(root, key, value, inserted);
        if (inserted) {
            ++currentSize;
        }
        return inserted;
    }

    // در صورت پیدا نشدن کلید، مقدار پیش‌فرض Value برگردانده می‌شود.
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

    // آرایه خروجی باید حداقل به اندازه size() خانه داشته باشد.
    // مقادیر به ترتیب صعودی کلیدها کپی می‌شوند.
    void copyInOrder(Value* output) const {
        int index = 0;
        copyInOrderHelper(root, output, index);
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
