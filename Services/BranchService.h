#ifndef BRANCH_SERVICE_H
#define BRANCH_SERVICE_H

#include <string>

#include "../Core/Repository.h"
#include "../Core/IRepositoryDataSource.h"
#include "../DataStructures/MyArrayList.h"
#include "RepositoryService.h"
#include "WorkspaceService.h"
#include "StagingService.h"
#include "RestoreService.h"

class BranchService {
private:
    Repository& repository;
    RepositoryService& repositoryService;
    IRepositoryDataSource& dataSource;
    WorkspaceService& workspaceService;
    StagingService& stagingService;
    RestoreService& restoreService;

    bool isValidBranchName(const std::string& branchName) const;
    bool isWorkspaceClean() const;

public:
    BranchService(
        Repository& repository,
        RepositoryService& repositoryService,
        IRepositoryDataSource& dataSource,
        WorkspaceService& workspaceService,
        StagingService& stagingService,
        RestoreService& restoreService
    );

    // ساخت شاخه جدید از آخرین کامیت شاخه فعلی
    bool createBranch(const std::string& branchName);

    // دریافت نام تمام شاخه‌ها
    bool getBranches(MyArrayList<std::string>& branches) const;

    // جابه‌جایی به یک شاخه
    bool checkoutBranch(const std::string& branchName);

    // جابه‌جایی مستقیم به یک کامیت و ورود به Detached HEAD
    bool checkoutCommit(const std::string& commitId);

    const std::string& getCurrentBranchName() const;
    bool isDetachedHead() const;
};

#endif
