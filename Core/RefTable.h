
#ifndef REF_TABLE_H
#define REF_TABLE_H

#include <string>
#include "../DataStructures/MyHashMap.h"

using namespace std;

class RefTable {
private:
    MyHashMap<string> refs;

public:
    RefTable();

    bool addRef(const string& branchName, const string& commitId);
    bool updateRef(const string& branchName, const string& commitId);
    bool removeRef(const string& branchName);

    bool getRef(const string& branchName, string& commitId) const;

    bool contains(const string& branchName) const;

    int getSize() const;
    bool isEmpty() const;
    void clear();
};

#endif
