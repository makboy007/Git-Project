
#ifndef LCA_H
#define LCA_H

#include <string>

#include "../Core/Repository.h"
#include "../DataStructures/MyHashMap.h"

using namespace std;

class LCA {
private:
    const Repository& repository;

    // جمع‌آوری تمام والدین یک کامیت همراه با فاصله آن‌ها
    bool collectAncestors(
        const string& commitId,
        MyHashMap<int>& ancestors
    ) const;

public:
    LCA(const Repository& repository);

    // پیدا کردن نزدیک‌ترین جد مشترک دو کامیت
    bool findLowestCommonAncestor(
        const string& firstCommitId,
        const string& secondCommitId,
        string& result
    ) const;
};

#endif
