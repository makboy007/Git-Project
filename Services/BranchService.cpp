#include "BranchService.h"

BranchService::BranchService(
    Repository& repository,
    RepositoryService& repositoryService,
    IRepositoryDataSource& dataSource,
    WorkspaceService& workspaceService,
    StagingService& stagingService,
    RestoreService& restoreService
)
    : repository(repository),
      repositoryService(repositoryService),
      dataSource(dataSource),
      workspaceService(workspaceService),
      stagingService(stagingService),
      restoreService(restoreService) {
}

bool BranchService::isValidBranchName(
    const std::string& branchName
) const {
    if (branchName.empty()) {
        return false;
    }

    for (char ch : branchName) {
        if (!((ch >= 'a' && ch <= 'z') ||
              (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') ||
              ch == '-' || ch == '_')) {
            return false;
        }
    }

    return true;
}

bool BranchService::isWorkspaceClean() const {
    MyArrayList<WorkspaceFileStatus> changedFiles;

    if (!workspaceService.scanWorkspace(changedFiles)) {
        return false;
    }

    if (changedFiles.size() != 0) {
        return false;
    }

    if (stagingService.hasStagedChanges()) {
        return false;
    }

    if (dataSource.hasActiveMerge()) {
        return false;
    }

    return true;
}

bool BranchService::createBranch(const std::string& branchName) {
    // ساخت شاخه در حالت Detached HEAD یا مخزن بدون کامیت مجاز نیست.
    if (repository.isDetachedHead() || repository.isEmpty()) {
        return false;
    }

    if (!isValidBranchName(branchName) ||
        repository.hasBranch(branchName)) {
        return false;
    }

    const std::string& parentBranch = repository.getCurrentBranchName();
    std::string forkCommitId;

    if (parentBranch.empty() ||
        !repository.getHeadCommitId(parentBranch, forkCommitId) ||
        forkCommitId.empty()) {
        return false;
    }

    return repositoryService.createBranch(
        branchName,
        parentBranch,
        forkCommitId
    );
}

bool BranchService::getBranches(
    MyArrayList<std::string>& result
) const {
    result.clear();

    int count = repository.getBranchCount();
    if (count <= 0) {
        return false;
    }

    std::string* names = new std::string[count];
    repository.copyBranchNames(names);

    for (int i = 0; i < count; i++) {
        result.add(names[i]);
    }

    delete[] names;
    return true;
}

bool BranchService::checkoutBranch(const std::string& branchName) {
    if (!repository.hasBranch(branchName)) {
        return false;
    }

    if (repository.getCurrentBranchName() == branchName) {
        return true;
    }

    if (repository.isEmpty() || !isWorkspaceClean()) {
        return false;
    }

    Commit* targetCommit = repository.getHeadCommit(branchName);
    if (targetCommit == nullptr) {
        return false;
    }

    if (!restoreService.checkoutCommitFiles(targetCommit)) {
        return false;
    }

    return repositoryService.checkoutBranch(branchName);
}

bool BranchService::checkoutCommit(const std::string& commitId) {
    if (repository.isEmpty() ||
        !repository.hasCommit(commitId) ||
        !isWorkspaceClean()) {
        return false;
    }

    if (repository.isDetachedHead() &&
        repository.getCurrentCommit() != nullptr &&
        repository.getCurrentCommit()->getId() == commitId) {
        return true;
    }

    Commit* targetCommit = repository.getCommit(commitId);
    if (targetCommit == nullptr) {
        return false;
    }

    if (!restoreService.checkoutCommitFiles(targetCommit)) {
        return false;
    }

    return repositoryService.checkoutCommit(commitId);
}

const std::string& BranchService::getCurrentBranchName() const {
    return repository.getCurrentBranchName();
}

bool BranchService::isDetachedHead() const {
    return repository.isDetachedHead();
}
