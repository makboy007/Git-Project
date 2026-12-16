#include "MyPriorityQueue.h"

MyPriorityQueue::MyPriorityQueue() {
    currentCapacity = 10;
    currentSize = 0;
    heap = new Item[currentCapacity];
}

MyPriorityQueue::MyPriorityQueue(const MyPriorityQueue& other) {
    heap = nullptr;
    currentSize = 0;
    currentCapacity = 0;
    copyFrom(other);
}

MyPriorityQueue& MyPriorityQueue::operator=(const MyPriorityQueue& other) {
    if (this != &other) {
        delete[] heap;
        heap = nullptr;
        currentSize = 0;
        currentCapacity = 0;
        copyFrom(other);
    }

    return *this;
}

MyPriorityQueue::~MyPriorityQueue() {
    delete[] heap;
}

void MyPriorityQueue::copyFrom(const MyPriorityQueue& other) {
    currentCapacity = other.currentCapacity;
    currentSize = other.currentSize;

    heap = new Item[currentCapacity];

    for (int i = 0; i < currentSize; i++) {
        heap[i] = other.heap[i];
    }
}

void MyPriorityQueue::resize() {
    currentCapacity = currentCapacity * 2;

    Item* newHeap = new Item[currentCapacity];

    for (int i = 0; i < currentSize; i++) {
        newHeap[i] = heap[i];
    }

    delete[] heap;
    heap = newHeap;
}

bool MyPriorityQueue::hasHigherPriority(const Item& first, const Item& second) const {
    if (first.score != second.score) {
        return first.score > second.score;
    }

    // اگر امتیاز برابر باشد، کامیت جدیدتر اولویت بیشتری دارد.
    return first.commitOrder > second.commitOrder;
}

void MyPriorityQueue::heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;

        if (hasHigherPriority(heap[index], heap[parent])) {
            Item temp = heap[index];
            heap[index] = heap[parent];
            heap[parent] = temp;

            index = parent;
        } else {
            break;
        }
    }
}

void MyPriorityQueue::heapifyDown(int index) {
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int highest = index;

        if (left < currentSize &&
            hasHigherPriority(heap[left], heap[highest])) {
            highest = left;
        }

        if (right < currentSize &&
            hasHigherPriority(heap[right], heap[highest])) {
            highest = right;
        }

        if (highest == index) {
            break;
        }

        Item temp = heap[index];
        heap[index] = heap[highest];
        heap[highest] = temp;

        index = highest;
    }
}

void MyPriorityQueue::push(const string& commitId, int score, int commitOrder) {
    if (currentSize == currentCapacity) {
        resize();
    }

    heap[currentSize] = Item(commitId, score, commitOrder);

    heapifyUp(currentSize);
    currentSize++;
}

bool MyPriorityQueue::top(Item& result) const {
    if (currentSize == 0) {
        return false;
    }

    result = heap[0];
    return true;
}

bool MyPriorityQueue::pop() {
    if (currentSize == 0) {
        return false;
    }

    heap[0] = heap[currentSize - 1];
    heap[currentSize - 1] = Item();
    currentSize--;

    if (currentSize > 0) {
        heapifyDown(0);
    }

    return true;
}

int MyPriorityQueue::size() const {
    return currentSize;
}

bool MyPriorityQueue::isEmpty() const {
    return currentSize == 0;
}

void MyPriorityQueue::clear() {
    for (int i = 0; i < currentSize; i++) {
        heap[i] = Item();
    }

    currentSize = 0;
}
