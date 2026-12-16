
#ifndef MY_LINKED_LIST_H
#define MY_LINKED_LIST_H

template <typename T>
class MyLinkedList {
private:

    struct Node {
        T data;
        Node* next;
        Node* prev;

        Node(const T& value) {
            data = value;
            next = nullptr;
            prev = nullptr;
        }
    };

    Node* head;
    Node* tail;
    int currentSize;

    void copyFrom(const MyLinkedList& other) {
        Node* current = other.head;

        while (current != nullptr) {
            addLast(current->data);
            current = current->next;
        }
    }

public:
    MyLinkedList() {
        head = nullptr;
        tail = nullptr;
        currentSize = 0;
    }

    MyLinkedList(const MyLinkedList& other) {
        head = nullptr;
        tail = nullptr;
        currentSize = 0;

        copyFrom(other);
    }

    MyLinkedList& operator=(const MyLinkedList& other) {
        if (this == &other) {
            return *this;
        }

        clear();
        copyFrom(other);

        return *this;
    }

    ~MyLinkedList() {
        clear();
    }

    void addLast(const T& value) {
        Node* newNode = new Node(value);

        if (isEmpty()) {
            head = newNode;
            tail = newNode;
        }
        else {
            newNode->prev = tail;
            tail->next = newNode;
            tail = newNode;
        }

        currentSize++;
    }

    bool get(int index, T& result) const {
        if (index < 0 || index >= currentSize) {
            return false;
        }

        Node* current;

        // از سمتی شروع می‌کنیم که به عنصر نزدیک‌تر است
        if (index < currentSize / 2) {
            current = head;

            for (int i = 0; i < index; i++) {
                current = current->next;
            }
        }
        else {
            current = tail;

            for (int i = currentSize - 1; i > index; i--) {
                current = current->prev;
            }
        }

        result = current->data;
        return true;
    }

    bool getFromEnd(int index, T& result) const {
        if (index < 0 || index >= currentSize) {
            return false;
        }

        Node* current = tail;

        for (int i = 0; i < index; i++) {
            current = current->prev;
        }

        result = current->data;
        return true;
    }


    void copyReverse(T* output) const {
        Node* current = tail;
        int i = 0;

        while (current != nullptr) {
            output[i] = current->data;
            current = current->prev;
            i++;
        }
    }

  
    bool removeFirst() {
        if (isEmpty()) {
            return false;
        }

        Node* nodeToDelete = head;

        if (head == tail) {
            head = nullptr;
            tail = nullptr;
        }
        else {
            head = head->next;
            head->prev = nullptr;
        }

        delete nodeToDelete;
        currentSize--;

        return true;
    }


    bool removeLast() {
        if (isEmpty()) {
            return false;
        }

        Node* nodeToDelete = tail;

        if (head == tail) {
            head = nullptr;
            tail = nullptr;
        }
        else {
            tail = tail->prev;
            tail->next = nullptr;
        }

        delete nodeToDelete;
        currentSize--;

        return true;
    }

    bool contains(const T& value) const {
        Node* current = head;

        while (current != nullptr) {
            if (current->data == value) {
                return true;
            }

            current = current->next;
        }

        return false;
    }

    int size() const {
        return currentSize;
    }

    bool isEmpty() const {
        return currentSize == 0;
    }

    void clear() {
        Node* current = head;

        while (current != nullptr) {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }

        head = nullptr;
        tail = nullptr;
        currentSize = 0;
    }
};

#endif
