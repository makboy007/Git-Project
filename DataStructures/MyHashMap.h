
#ifndef MY_HASH_MAP_H
#define MY_HASH_MAP_H

#include <iostream>
#include <string>

using namespace std;

template <typename ValueType>
class MyHashMap {
private:
    struct Node {
        string key;
        ValueType value;
        Node* next;

        Node(const string& k, const ValueType& v) {
            key = k;
            value = v;
            next = nullptr;
        }
    };

    Node** buckets;
    int currentSize;
    int currentCapacity;

    // تبدیل کلید رشته‌ای به اندیس آرایه
    int hashFunction(const string& key) const {
        unsigned long long hash = 0;

        for (int i = 0; i < (int)key.length(); i++) {
            hash = hash * 31 + key[i];
        }

        return hash % currentCapacity;
    }

    // افزایش ظرفیت و انتقال گره‌ها به آرایه جدید
    void resize() {
        int newCapacity = currentCapacity * 2;

        Node** newBuckets = new Node * [newCapacity];

        for (int i = 0; i < newCapacity; i++) {
            newBuckets[i] = nullptr;
        }

        for (int i = 0; i < currentCapacity; i++) {
            Node* current = buckets[i];

            while (current != nullptr) {
                Node* nextNode = current->next;

                unsigned long long hash = 0;

                for (int j = 0; j < (int)current->key.length(); j++) {
                    hash = hash * 31 + current->key[j];
                }

                int index = hash % newCapacity;

                current->next = newBuckets[index];
                newBuckets[index] = current;

                current = nextNode;
            }
        }

        delete[] buckets;

        buckets = newBuckets;
        currentCapacity = newCapacity;
    }

public:
    MyHashMap() {
        currentCapacity = 10;
        currentSize = 0;

        buckets = new Node * [currentCapacity];

        for (int i = 0; i < currentCapacity; i++) {
            buckets[i] = nullptr;
        }
    }

    MyHashMap(const MyHashMap& other) {
        currentCapacity = other.currentCapacity;
        currentSize = 0;

        buckets = new Node * [currentCapacity];

        for (int i = 0; i < currentCapacity; i++) {
            buckets[i] = nullptr;

            Node* current = other.buckets[i];

            while (current != nullptr) {
                put(current->key, current->value);
                current = current->next;
            }
        }
    }

    MyHashMap& operator=(const MyHashMap& other) {
        if (this == &other) {
            return *this;
        }

        clear();

        delete[] buckets;

        currentCapacity = other.currentCapacity;
        buckets = new Node * [currentCapacity];

        for (int i = 0; i < currentCapacity; i++) {
            buckets[i] = nullptr;
        }

        for (int i = 0; i < other.currentCapacity; i++) {
            Node* current = other.buckets[i];

            while (current != nullptr) {
                put(current->key, current->value);
                current = current->next;
            }
        }

        return *this;
    }

    ~MyHashMap() {
        clear();
        delete[] buckets;
    }

    void put(const string& key, const ValueType& value) {

        int index = hashFunction(key);

        Node* current = buckets[index];

        while (current != nullptr) {
            if (current->key == key) {
                current->value = value;
                return;
            }

            current = current->next;
        }

        // بررسی ضریب بار قبل از اضافه کردن عنصر جدید
        if ((currentSize + 1) * 4 > currentCapacity * 3) {
            resize();
            index = hashFunction(key);
        }

        Node* newNode = new Node(key, value);

        newNode->next = buckets[index];
        buckets[index] = newNode;

        currentSize++;
    }

   
    bool get(const string& key, ValueType& result) const {
        int index = hashFunction(key);

        Node* current = buckets[index];

        while (current != nullptr) {
            if (current->key == key) {
                result = current->value;
                return true;
            }

            current = current->next;
        }

        return false;
    }

    // بررسی وجود یک کلید
    bool containsKey(const string& key) const {
        int index = hashFunction(key);

        Node* current = buckets[index];

        while (current != nullptr) {
            if (current->key == key) {
                return true;
            }

            current = current->next;
        }

        return false;
    }

    bool remove(const string& key) {
        int index = hashFunction(key);

        Node* current = buckets[index];
        Node* previous = nullptr;

        while (current != nullptr) {

            if (current->key == key) {

                if (previous == nullptr) {
                    buckets[index] = current->next;
                }
                else {
                    previous->next = current->next;
                }

                delete current;
                currentSize--;

                return true;
            }

            previous = current;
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
        for (int i = 0; i < currentCapacity; i++) {

            Node* current = buckets[i];

            while (current != nullptr) {
                Node* nextNode = current->next;

                delete current;

                current = nextNode;
            }

            buckets[i] = nullptr;
        }

        currentSize = 0;
    }

    int capacity() const {
        return currentCapacity;
    }
};

#endif
