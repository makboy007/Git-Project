
#include "RefTable.h"

RefTable::RefTable() {
}

bool RefTable::addRef(const string& branchName, const string& commitId) {
    if (refs.containsKey(branchName)) {
        return false;
    }

    refs.put(branchName, commitId);
    return true;
}

bool RefTable::updateRef(const string& branchName, const string& commitId) {
    if (!refs.containsKey(branchName)) {
        return false;
    }

    refs.put(branchName, commitId);
    return true;
}

bool RefTable::removeRef(const string& branchName) {
    return refs.remove(branchName);
}

// دریافت شناسه کامیت مربوط به یک شاخه
bool RefTable::getRef(const string& branchName, string& commitId) const {
    return refs.get(branchName, commitId);
}

bool RefTable::contains(const string& branchName) const {
    return refs.containsKey(branchName);
}

int RefTable::getSize() const {
    return refs.size();
}

bool RefTable::isEmpty() const {
    return refs.isEmpty();
}


void RefTable::clear() {
    refs.clear();
}
