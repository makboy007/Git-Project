#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "Commit.h"
#include "RefTable.h"
#include "StagingArea.h"
#include "../DataStructures/BST.h"
#include "../DataStructures/BranchTree.h"

using namespace std;

class Repository {
private:
    BST<string, Commit*> commits;
    BranchTree branches;    // ساختار درختی شاخه‌ها
    RefTable refs;// شناسه آخرین کامیت هر شاخه
    StagingArea stagingArea;
    string currentBranchName;    // نام شاخه فعلی
    bool detachedHead;
    string detachedCommitId;

public:
    Repository();
    ~Repository();

    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;

    // ساخت مخزن و شاخه اولیه
    bool initialize(const string& initialBranchName);

    // پاک‌سازی کامل اطلاعات مخزن برای بارگذاری مخزن دیگر
    void clear();

    // اضافه کردن کامیت به مخزن و شاخه
    bool addCommit(Commit* commit, const string& branchName);

    // دریافت کامیت با شناسه
    Commit* getCommit(const string& commitId) const;

    bool hasCommit(const string& commitId) const;

    // ساخت شاخه جدید
    bool createBranch(
        const string& branchName,
        const string& parentBranchName,
        const string& forkCommitId
    );

    // تغییر شاخه فعلی
    bool checkoutBranch(const string& branchName);

    // رفتن مستقیم به یک کامیت
    bool checkoutCommit(const string& commitId);
    bool isDetachedHead() const;

    // دریافت شناسه آخرین کامیت شاخه
    bool getHeadCommitId(
        const string& branchName,
        string& commitId
    ) const;

    // دریافت آخرین کامیت شاخه
    Commit* getHeadCommit(const string& branchName) const;

    // دریافت آخرین کامیت شاخه فعلی
    Commit* getCurrentCommit() const;

    const string& getCurrentBranchName() const;

    bool hasBranch(const string& branchName) const;

    int getCommitCount() const;
    int getBranchCount() const;

    bool isEmpty() const;

    StagingArea& getStagingArea();
    const StagingArea& getStagingArea() const;

    // دریافت تعداد کامیت‌های اختصاصی یک شاخه
    int getBranchCommitCount(const string& branchName) const;

    // کپی تاریخچه اختصاصی شاخه از جدید به قدیم
    bool copyBranchCommitHistory(
        const string& branchName,
        string* output,
        int outputCapacity
    ) const;

    // دریافت شاخه والد
    bool getBranchParent(
        const string& branchName,
        string& parentName
    ) const;

    // دریافت شناسه کامیت نقطه انشعاب
    bool getBranchForkCommitId(
        const string& branchName,
        string& forkCommitId
    ) const;

    // کپی تمام اشاره‌گرهای کامیت‌های مخزن
    void copyAllCommits(Commit** output) const;
    void copyBranchNames(string* output) const;
};

#endif