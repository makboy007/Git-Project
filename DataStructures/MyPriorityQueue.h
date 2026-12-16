#ifndef MY_PRIORITY_QUEUE_H
#define MY_PRIORITY_QUEUE_H

#include <string>
using namespace std;

class MyPriorityQueue {
public:
    struct Item {
        string commitId;
        int score;
        int commitOrder;

        Item() {
            commitId = "";
            score = 0;
            commitOrder = 0;
        }

        Item(const string& id, int s, int order) {
            commitId = id;
            score = s;
            commitOrder = order;
        }
    };

private:
    Item* heap;
    int currentSize;
    int currentCapacity;

    void resize();
    void heapifyUp(int index);
    void heapifyDown(int index);
    bool hasHigherPriority(const Item& first, const Item& second) const;

    void copyFrom(const MyPriorityQueue& other);

public:
    MyPriorityQueue();
    MyPriorityQueue(const MyPriorityQueue& other);
    MyPriorityQueue& operator=(const MyPriorityQueue& other);
    ~MyPriorityQueue();

    void push(const string& commitId, int score, int commitOrder);
    bool top(Item& result) const;
    bool pop();

    int size() const;
    bool isEmpty() const;
    void clear();
};

#endif
