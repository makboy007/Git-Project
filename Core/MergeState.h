#ifndef MERGE_STATE_H
#define MERGE_STATE_H

#include <string>
#include "Conflict.h"
#include "../DataStructures/MyArrayList.h"

using namespace std;

class MergeState {
private:
    string sourceBranch;
    string targetBranch;

    MyArrayList<Conflict> conflicts;

    bool active;

public:
    MergeState();

    // شروع عملیات Merge
    bool startMerge(
        const string& sourceBranch,
        const string& targetBranch
    );

    // اضافه کردن یک تعارض
    bool addConflict(const Conflict& conflict);

    // دریافت تعارض با اندیس
    Conflict getConflict(int index) const;

    // حل کردن تعارض با مسیر فایل
    bool resolveConflict(const string& filePath);

    // بررسی وجود تعارض حل‌نشده
    bool hasUnresolvedConflicts() const;

    // بررسی فعال بودن عملیات Merge
    bool isActive() const;

    // پایان عملیات Merge
    bool finishMerge();

    // پاک کردن اطلاعات عملیات Merge
    void clear();

    // دریافت نام شاخه مبدأ
    const string& getSourceBranch() const;

    // دریافت نام شاخه مقصد
    const string& getTargetBranch() const;

    // دریافت تعداد تعارض‌ها
    int getConflictCount() const;
};

#endif