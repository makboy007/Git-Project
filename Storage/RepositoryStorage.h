

#ifndef REPOSITORY_STORAGE_H
#define REPOSITORY_STORAGE_H

#include <string>

#include "../Core/Commit.h"
#include "../Core/IRepositoryDataSource.h"

using namespace std;

class RepositoryStorage : public IRepositoryDataSource {

private:

    string repositoryPath;

    // ساخت مسیر پوشه یک کامیت
    string getCommitDirectory(const string& commitId) const;

    // ساخت مسیر فایل یک شاخه
    string getBranchPath(const string& branchName) const;

    // بررسی معتبر بودن شناسه یا نام شاخه
    bool isValidIdentifier(const string& id) const;
    bool isValidRelativeFilePath(const string& path) const;


public:

    explicit RepositoryStorage(const string& projectPath = ".");

    void setProjectPath(const string& projectPath) override;


    // --------------------------------------------------
    // Repository Initialization
    // --------------------------------------------------

    // ایجاد ساختار اولیه مخزن
    bool initialize(const string& initialBranchName) override;


    // --------------------------------------------------
    // IRepositoryDataSource Implementation
    // --------------------------------------------------

    // بررسی وجود مخزن
    bool isInitialized() const override;

    // خواندن نام شاخه فعلی از HEAD
    bool loadCurrentBranch(
        string& branchName
    ) const override;

    bool saveCurrentBranch(const string& branchName) const override;
    bool loadHead(string& value, bool& detached) const override;
    bool saveDetachedHead(const string& commitId) const override;
    bool hasActiveMerge() const override;

    // بازیابی کامیت
    bool loadCommit(
        const string& commitId,
        Commit*& output
    ) const override;

    // دریافت تعداد شاخه‌ها
    int getBranchCount() const override;

    // دریافت نام شاخه‌ها
    bool getBranchNames(
        string* output,
        int outputCapacity
    ) const override;

    // دریافت تعداد کامیت‌های ذخیره‌شده
    int getCommitCount() const override;

    // دریافت شناسه کامیت‌ها
    bool getCommitIds(
        string* output,
        int outputCapacity
    ) const override;

    // بازیابی اطلاعات کامل شاخه
    bool loadBranch(
        const string& branchName,
        string& headCommitId,
        string& parentBranchName,
        string& forkCommitId
    ) const override;


    // --------------------------------------------------
    // Storage Specific Operations
    // --------------------------------------------------

    // ذخیره اطلاعات کامیت
    bool saveCommit(const Commit& commit) const override;

    bool saveFileContent(const string& commitId,
        const string& relativePath, const string& content) const override;
    bool loadFileContent(const string& commitId,
        const string& relativePath, string& content) const override;
    bool removeCommitData(const string& commitId) const override;

    // بررسی وجود کامیت
    bool commitExists(const string& commitId) const;

    // ذخیره اطلاعات کامل شاخه
    bool saveBranch(
        const string& branchName,
        const string& headCommitId,
        const string& parentBranchName = "",
        const string& forkCommitId = ""
    ) const override;

    // به‌روزرسانی HEAD یک شاخه
    bool updateBranchHead(
        const string& branchName,
        const string& commitId
    ) const override;


    // ذخیره وضعیت Merge
    bool saveMergeState(
        const string& content
    ) const override;

    // بازیابی وضعیت Merge
    bool loadMergeState(
        string& content
    ) const override;

    // پاک کردن وضعیت Merge
    bool clearMergeState() const override;

    // ذخیره و بازیابی اطلاعات Staging
    bool saveStagingData(const string& content) const override;
    bool loadStagingData(string& content) const override;


};

#endif
