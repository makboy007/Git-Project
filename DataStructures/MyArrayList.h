
#ifndef MY_ARRAY_LIST_H
#define MY_ARRAY_LIST_H

#include <iostream>
#include <stdexcept>
using namespace std;

template <typename T>
class MyArrayList {
private:
    T* data;
    int currentSize;
    int currentCapacity;

    // افزایش ظرفیت آرایه در صورت پر شدن
    void ensureCapacity(int newCapacity) {
        if (newCapacity <= currentCapacity) {
            return;
        }

        int capacity = currentCapacity;

        if (capacity == 0) {
            capacity = 4;
        }

        while (capacity < newCapacity) {
            capacity *= 2;
        }

        T* newData = new T[capacity];

        for (int i = 0; i < currentSize; i++) {
            newData[i] = data[i];
        }

        delete[] data;

        data = newData;
        currentCapacity = capacity;
    }

public:

    // سازنده پیش‌فرض
    MyArrayList() {
        currentCapacity = 4;
        currentSize = 0;
        data = new T[currentCapacity];
    }

    // سازنده با ظرفیت دلخواه
    MyArrayList(int capacity) {
        if (capacity < 1) {
            capacity = 4;
        }

        currentCapacity = capacity;
        currentSize = 0;
        data = new T[currentCapacity];
    }

    // سازنده کپی
    MyArrayList(const MyArrayList& other) {
        currentSize = other.currentSize;
        currentCapacity = other.currentCapacity;

        data = new T[currentCapacity];

        for (int i = 0; i < currentSize; i++) {
            data[i] = other.data[i];
        }
    }

    // عملگر انتساب
    MyArrayList& operator=(const MyArrayList& other) {
        if (this == &other) {
            return *this;
        }

        T* newData = new T[other.currentCapacity];

        for (int i = 0; i < other.currentSize; i++) {
            newData[i] = other.data[i];
        }

        delete[] data;

        data = newData;
        currentSize = other.currentSize;
        currentCapacity = other.currentCapacity;

        return *this;
    }

    // مخرب
    ~MyArrayList() {
        delete[] data;
    }

    // اضافه کردن عنصر به انتهای آرایه
    void add(const T& value) {
        T temp = value;

        ensureCapacity(currentSize + 1);

        data[currentSize] = temp;
        currentSize++;
    }

    // درج عنصر در موقعیت مشخص
    void insert(int index, const T& value) {
        if (index < 0 || index > currentSize) {
            throw out_of_range("Invalid index");
        }

        T temp = value;

        ensureCapacity(currentSize + 1);

        for (int i = currentSize; i > index; i--) {
            data[i] = data[i - 1];
        }

        data[index] = temp;
        currentSize++;
    }

    // حذف عنصر از موقعیت مشخص
    T removeAt(int index) {
        if (index < 0 || index >= currentSize) {
            throw out_of_range("Invalid index");
        }

        T removedValue = data[index];

        for (int i = index; i < currentSize - 1; i++) {
            data[i] = data[i + 1];
        }

        currentSize--;

        return removedValue;
    }

    // حذف اولین عنصر با مقدار مشخص
    bool remove(const T& value) {
        int index = indexOf(value);

        if (index == -1) {
            return false;
        }

        removeAt(index);
        return true;
    }

    // دریافت عنصر با اندیس مشخص
    T get(int index) const {
        if (index < 0 || index >= currentSize) {
            throw out_of_range("Invalid index");
        }

        return data[index];
    }

    // تغییر مقدار یک عنصر
    void set(int index, const T& value) {
        if (index < 0 || index >= currentSize) {
            throw out_of_range("Invalid index");
        }

        data[index] = value;
    }

    // پیدا کردن اندیس یک عنصر
    int indexOf(const T& value) const {
        for (int i = 0; i < currentSize; i++) {
            if (data[i] == value) {
                return i;
            }
        }

        return -1;
    }

    // بررسی وجود یک عنصر
    bool contains(const T& value) const {
        return indexOf(value) != -1;
    }

    // بررسی خالی بودن آرایه
    bool isEmpty() const {
        return currentSize == 0;
    }

    // دریافت تعداد عناصر
    int size() const {
        return currentSize;
    }

    // دریافت ظرفیت آرایه
    int capacity() const {
        return currentCapacity;
    }

    // حذف تمام عناصر
    void clear() {
        for (int i = 0; i < currentSize; i++) {
            data[i] = T();
        }

        currentSize = 0;
    }

    // دسترسی مستقیم به عنصر با اندیس
    T& operator[](int index) {
        return data[index];
    }

    const T& operator[](int index) const {
        return data[index];
    }

    // دریافت اولین عنصر
    T front() const {
        if (isEmpty()) {
            throw out_of_range("Array is empty");
        }

        return data[0];
    }

    // دریافت آخرین عنصر
    T back() const {
        if (isEmpty()) {
            throw out_of_range("Array is empty");
        }

        return data[currentSize - 1];
    }

    // حذف آخرین عنصر
    T popBack() {
        if (isEmpty()) {
            throw out_of_range("Array is empty");
        }

        return removeAt(currentSize - 1);
    }
};

#endif
