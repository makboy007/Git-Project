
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

    string baseCommitId;
    string targetCommitId;
    string sourceCommitId;

    MyArrayList<Conflict> conflicts;

    bool active;

public:

    MergeState();

    // شروع Merge با اطلاعات شاخه‌ها و کامیت‌ها
    bool startMerge(
        const string& sourceBranch,
        const string& targetBranch,
        const string& baseCommitId,
        const string& targetCommitId,
        const string& sourceCommitId
    );

    // سازگاری با نسخه قبلی
    bool startMerge(
        const string& sourceBranch,
        const string& targetBranch
    );

    // اضافه کردن تعارض
    bool addConflict(
        const Conflict& conflict
    );

    // دریافت تعارض
    Conflict getConflict(int index) const;

    // حل تعارض
    bool resolveConflict(
        const string& filePath
    );

    // بررسی تعارض‌های حل‌نشده
    bool hasUnresolvedConflicts() const;

    // بررسی فعال بودن Merge
    bool isActive() const;

    // پایان Merge
    bool finishMerge();

    // پاک کردن اطلاعات
    void clear();

    // Getters
    const string& getSourceBranch() const;
    const string& getTargetBranch() const;

    const string& getBaseCommitId() const;
    const string& getTargetCommitId() const;
    const string& getSourceCommitId() const;

    int getConflictCount() const;

    // ذخیره و بازیابی اطلاعات
    bool serialize(string& output) const;
    bool deserialize(const string& input);
};

#endif
