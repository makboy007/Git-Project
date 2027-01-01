#include "RepositoryService.h"
#include <sstream>
#include <iomanip>
#include "../Core/StagingArea.h"

RepositoryService::RepositoryService(Repository& repo,
    IRepositoryDataSource& source) : repository(repo), dataSource(source) {}

bool RepositoryService::initialize(const std::string& initialBranchName) {
    if (!dataSource.initialize(initialBranchName)) return false;
    return repository.initialize(initialBranchName);
}

bool RepositoryService::restoreBranch(const std::string& branchName,
    const std::string& parentName, const std::string& forkId,
    const std::string& headId) {
    if (!parentName.empty()) {
        if (!repository.createBranch(branchName, parentName, forkId)) return false;
    }

    // Reconstruct this branch's first-parent chain from fork to HEAD.
    std::string* reverseIds = nullptr;
    int count = 0;
    if (!headId.empty()) {
        std::string cursor = headId;
        while (!cursor.empty() && cursor != forkId) {
            Commit* c = nullptr;
            if (!dataSource.loadCommit(cursor, c) || c == nullptr) {
                delete c; delete[] reverseIds; return false;
            }
            std::string parent = c->getParentCommitId();
            delete c;
            std::string* grown = new std::string[count + 1];
            for (int i = 0; i < count; ++i) grown[i] = reverseIds[i];
            grown[count++] = cursor;
            delete[] reverseIds;
            reverseIds = grown;
            cursor = parent;
            if (count > dataSource.getCommitCount()) { delete[] reverseIds; return false; }
        }
        if (cursor != forkId && !forkId.empty()) { delete[] reverseIds; return false; }
    }

    for (int i = count - 1; i >= 0; --i) {
        Commit* commit = nullptr;
        if (!dataSource.loadCommit(reverseIds[i], commit) || commit == nullptr) {
            delete commit; delete[] reverseIds; return false;
        }
        // A merge's second parent may belong to a sibling branch. Its existence
        // is validated after all branches have been restored by the data source.
        if (!repository.addCommit(commit, branchName)) {
            delete commit; delete[] reverseIds; return false;
        }
    }
    delete[] reverseIds;
    return true;
}

bool RepositoryService::load() {
    repository.clear();
    if (!dataSource.isInitialized()) return false;

    int branchCount = dataSource.getBranchCount();
    int commitCount = dataSource.getCommitCount();
    if (branchCount <= 0 || commitCount < 0) return false;

    std::string* names = new std::string[branchCount];
    if (!dataSource.getBranchNames(names, branchCount)) { delete[] names; return false; }

    int rootIndex = -1;
    for (int i = 0; i < branchCount; ++i) {
        std::string h, p, f;
        if (!dataSource.loadBranch(names[i], h, p, f)) { delete[] names; return false; }
        if (p.empty()) {
            if (rootIndex != -1) { delete[] names; return false; }
            rootIndex = i;
        }
    }
    if (rootIndex == -1) { delete[] names; return false; }

    std::string rootHead, parent, fork;
    if (!dataSource.loadBranch(names[rootIndex], rootHead, parent, fork) ||
        !repository.initialize(names[rootIndex]) ||
        !restoreBranch(names[rootIndex], "", "", rootHead)) {
        delete[] names; return false;
    }

    bool* done = new bool[branchCount];
    for (int i = 0; i < branchCount; ++i) done[i] = (i == rootIndex);
    int completed = 1;
    bool progress = true;
    while (completed < branchCount && progress) {
        progress = false;
        for (int i = 0; i < branchCount; ++i) {
            if (done[i]) continue;
            std::string h, p, f;
            if (!dataSource.loadBranch(names[i], h, p, f)) continue;
            bool parentReady = false;
            for (int j = 0; j < branchCount; ++j)
                if (done[j] && names[j] == p) parentReady = true;
            if (!parentReady) continue;
            if (!restoreBranch(names[i], p, f, h)) { delete[] done; delete[] names; return false; }
            done[i] = true; ++completed; progress = true;
        }
    }

    std::string headValue;
    bool detached = false;
    bool ok = completed == branchCount &&
        dataSource.loadHead(headValue, detached);

    if (ok) {
        if (detached) {
            ok = repository.checkoutCommit(headValue);
        }
        else {
            ok = repository.checkoutBranch(headValue);
        }
    }

    // بازیابی اطلاعات Staging پس از بازیابی شاخه و HEAD
    if (ok) {
        std::string stagingContent;
        if (!dataSource.loadStagingData(stagingContent)) {
            ok = false;
        }
        else {
            StagingArea& staging = repository.getStagingArea();
            staging.clear();

            std::istringstream input(stagingContent);
            std::string line;
            while (std::getline(input, line)) {
                if (line.empty()) continue;

                std::istringstream row(line);
                int typeValue = -1;
                std::string hash;
                std::string path;

                if (!(row >> typeValue >> std::quoted(hash) >> std::quoted(path)) ||
                    typeValue < 0 || typeValue > 2 || path.empty()) {
                    ok = false;
                    break;
                }

                ChangeType type = static_cast<ChangeType>(typeValue);
                if (!staging.addEntry(path, type, hash)) {
                    ok = false;
                    break;
                }
            }
        }
    }

    delete[] done; delete[] names;
    return ok;
}

bool RepositoryService::persistCommit(Commit* commit, const std::string& branchName) {
    if (commit == nullptr || !repository.hasBranch(branchName) ||
        dataSource.commitExists(commit->getId())) return false;
    std::string oldHead;
    if (!repository.getHeadCommitId(branchName, oldHead) ||
        commit->getParentCommitId() != oldHead) return false;
    if (!dataSource.saveCommit(*commit)) {
        dataSource.removeCommitData(commit->getId());
        return false;
    }
    if (!dataSource.updateBranchHead(branchName, commit->getId())) {
        dataSource.removeCommitData(commit->getId());
        return false;
    }
    if (!repository.addCommit(commit, branchName)) {
        dataSource.updateBranchHead(branchName, oldHead);
        dataSource.removeCommitData(commit->getId());
        return false;
    }
    return true;
}

bool RepositoryService::saveFileContent(const std::string& commitId,
    const std::string& relativePath, const std::string& content) const {
    return dataSource.saveFileContent(commitId, relativePath, content);
}

bool RepositoryService::removeCommitData(const std::string& commitId) const {
    return dataSource.removeCommitData(commitId);
}

bool RepositoryService::createBranch(const std::string& name,
    const std::string& parent, const std::string& fork) {
    if (repository.hasBranch(name) || !repository.hasCommit(fork) ||
        !repository.hasBranch(parent)) return false;
    if (!dataSource.saveBranch(name, fork, parent, fork)) return false;
    if (!repository.createBranch(name, parent, fork)) return false;
    return true;
}


Commit* RepositoryService::getCommit(const std::string& commitId) const {
    return repository.getCommit(commitId);
}

Commit* RepositoryService::getCurrentCommit() const {
    return repository.getCurrentCommit();
}

bool RepositoryService::isDetachedHead() const {
    return repository.isDetachedHead();
}

bool RepositoryService::checkoutBranch(const std::string& name) {
    if (!repository.hasBranch(name) || !dataSource.saveCurrentBranch(name)) return false;
    return repository.checkoutBranch(name);
}

bool RepositoryService::checkoutCommit(const std::string& commitId) {
    if (!repository.hasCommit(commitId) ||
        !dataSource.saveDetachedHead(commitId)) return false;

    return repository.checkoutCommit(commitId);
}


// --------------------------------------------------
// Load File Content
// --------------------------------------------------

bool RepositoryService::loadFileContent(
    const std::string& commitId,
    const std::string& relativePath,
    std::string& content
) const {

    content.clear();

    if (commitId.empty() ||
        relativePath.empty() ||
        !repository.hasCommit(commitId)) {
        return false;
    }

    return dataSource.loadFileContent(
        commitId,
        relativePath,
        content
    );
}


// --------------------------------------------------
// Has Active Merge
// --------------------------------------------------

bool RepositoryService::hasActiveMerge() const {

    return dataSource.hasActiveMerge();
}


// --------------------------------------------------
// Save Merge State
// --------------------------------------------------

bool RepositoryService::saveMergeState(
    const std::string& content
) const {

    return dataSource.saveMergeState(content);
}


// --------------------------------------------------
// Load Merge State
// --------------------------------------------------

bool RepositoryService::loadMergeState(
    std::string& content
) const {

    return dataSource.loadMergeState(content);
}


// --------------------------------------------------
// Clear Merge State
// --------------------------------------------------

bool RepositoryService::clearMergeState() const {

    return dataSource.clearMergeState();
}



// --------------------------------------------------
// Staging Persistence
// --------------------------------------------------

bool RepositoryService::saveStagingData(const std::string& content) const {
    return dataSource.saveStagingData(content);
}

bool RepositoryService::loadStagingData(std::string& content) const {
    return dataSource.loadStagingData(content);
}


void RepositoryService::setProjectPath(const std::string& projectPath) {
    dataSource.setProjectPath(projectPath);
}
