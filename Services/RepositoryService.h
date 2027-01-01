#ifndef REPOSITORY_SERVICE_H
#define REPOSITORY_SERVICE_H

#include "../Core/Repository.h"
#include "../Core/IRepositoryDataSource.h"

// Coordinates the in-memory Repository and a persistence implementation.
class RepositoryService {
private:
    Repository& repository;
    IRepositoryDataSource& dataSource;

    bool restoreBranch(const std::string& branchName,
        const std::string& parentName, const std::string& forkId,
        const std::string& headId);

public:
    RepositoryService(Repository& repository, IRepositoryDataSource& dataSource);

    bool initialize(const std::string& initialBranchName);
    bool load();

    // تغییر مسیر ذخیره‌سازی مخزن فعال
    void setProjectPath(const std::string& projectPath);
    bool persistCommit(Commit* commit, const std::string& branchName);
    bool saveFileContent(const std::string& commitId,
        const std::string& relativePath, const std::string& content) const;
    bool removeCommitData(const std::string& commitId) const;
    bool createBranch(const std::string& branchName,
        const std::string& parentBranchName, const std::string& forkCommitId);
    bool checkoutBranch(const std::string& branchName);
    bool checkoutCommit(const std::string& commitId);

    // Accessors used by history-aware services such as RevertService.
    Commit* getCommit(const std::string& commitId) const;
    Commit* getCurrentCommit() const;
    bool isDetachedHead() const;


    // خواندن محتوای فیزیکی یک فایل از کامیت
    bool loadFileContent(
        const std::string& commitId,
        const std::string& relativePath,
        std::string& content
    ) const;


    // بررسی وجود Merge فعال در Storage
    bool hasActiveMerge() const;

    // ذخیره وضعیت Merge
    bool saveMergeState(
        const std::string& content
    ) const;

    // خواندن وضعیت Merge
    bool loadMergeState(
        std::string& content
    ) const;

    // پاک کردن وضعیت Merge
    bool clearMergeState() const;

    // ذخیره و بازیابی اطلاعات Staging
    bool saveStagingData(const std::string& content) const;
    bool loadStagingData(std::string& content) const;


};

#endif
