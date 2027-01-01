
#ifndef IREPOSITORY_DATA_SOURCE_H
#define IREPOSITORY_DATA_SOURCE_H

#include <string>
#include "Commit.h"

class IRepositoryDataSource {
public:

    virtual ~IRepositoryDataSource() = default;

    virtual void setProjectPath(const std::string& projectPath) = 0;

    virtual bool isInitialized() const = 0;

    virtual bool initialize(
        const std::string& initialBranchName
    ) = 0;

    virtual bool loadCurrentBranch(
        std::string& branchName
    ) const = 0;

    virtual bool saveCurrentBranch(
        const std::string& branchName
    ) const = 0;

    virtual bool loadHead(
        std::string& value,
        bool& detached
    ) const = 0;

    virtual bool saveDetachedHead(
        const std::string& commitId
    ) const = 0;

    virtual bool hasActiveMerge() const = 0;

    // Merge state persistence
    virtual bool saveMergeState(
        const std::string& content
    ) const = 0;

    virtual bool loadMergeState(
        std::string& content
    ) const = 0;

    virtual bool clearMergeState() const = 0;

    // ذخیره و بازیابی اطلاعات ناحیه Staging
    virtual bool saveStagingData(const std::string& content) const = 0;
    virtual bool loadStagingData(std::string& content) const = 0;

    virtual int getCommitCount() const = 0;

    virtual bool getCommitIds(
        std::string* output,
        int outputCapacity
    ) const = 0;

    virtual bool loadCommit(
        const std::string& commitId,
        Commit*& output
    ) const = 0;

    virtual int getBranchCount() const = 0;

    virtual bool getBranchNames(
        std::string* output,
        int outputCapacity
    ) const = 0;

    virtual bool loadBranch(
        const std::string& branchName,
        std::string& headCommitId,
        std::string& parentBranchName,
        std::string& forkCommitId
    ) const = 0;

    virtual bool commitExists(
        const std::string& commitId
    ) const = 0;

    virtual bool saveCommit(
        const Commit& commit
    ) const = 0;

    virtual bool saveFileContent(
        const std::string& commitId,
        const std::string& relativePath,
        const std::string& content
    ) const = 0;

    virtual bool loadFileContent(
        const std::string& commitId,
        const std::string& relativePath,
        std::string& content
    ) const = 0;

    virtual bool removeCommitData(
        const std::string& commitId
    ) const = 0;

    virtual bool saveBranch(
        const std::string& branchName,
        const std::string& headCommitId,
        const std::string& parentBranchName = "",
        const std::string& forkCommitId = ""
    ) const = 0;

    virtual bool updateBranchHead(
        const std::string& branchName,
        const std::string& commitId
    ) const = 0;
};

#endif
