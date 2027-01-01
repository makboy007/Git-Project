#include "Repository.h"

Repository::Repository() {
    currentBranchName = "";
    detachedHead = false;
    detachedCommitId = "";
}

void Repository::clear() {
    int count = commits.size();
    if (count > 0) {
        Commit** allCommits = new Commit*[count];
        commits.copyInOrder(allCommits);
        for (int i = 0; i < count; ++i) {
            delete allCommits[i];
        }
        delete[] allCommits;
    }

    commits.clear();
    branches.clear();
    refs.clear();
    stagingArea.clear();
    currentBranchName = "";
    detachedHead = false;
    detachedCommitId = "";
}

Repository::~Repository() {
    // Repository مالک کامیت‌هایی است که با addCommit ثبت شده‌اند.
    int count = commits.size();

    if (count == 0) {
        return;
    }

    Commit** allCommits = new Commit * [count];

    commits.copyInOrder(allCommits);

    for (int i = 0; i < count; i++) {
        delete allCommits[i];
    }

    delete[] allCommits;
}

bool Repository::initialize(const string& initialBranchName) {
    if (initialBranchName.empty() || !branches.isEmpty()) {
        return false;
    }

    if (!branches.createRoot(initialBranchName)) {
        return false;
    }

    if (!refs.addRef(initialBranchName, "")) {
        branches.clear();
        return false;
    }

    currentBranchName = initialBranchName;
    detachedHead = false;
    detachedCommitId = "";

    return true;
}

bool Repository::addCommit(
    Commit* commit,
    const string& branchName
) {
    if (detachedHead || commit == nullptr || commit->getId().empty()) {
        return false;
    }

    if (!branches.contains(branchName) ||
        !refs.contains(branchName)) {
        return false;
    }

    const string& commitId = commit->getId();

    if (commits.contains(commitId)) {
        return false;
    }

    string currentHeadId;

    if (!refs.getRef(branchName, currentHeadId)) {
        return false;
    }

    // والد اول باید آخرین کامیت همین شاخه باشد.
    if (commit->getParentCommitId() != currentHeadId) {
        return false;
    }

    // اگر والد دوم وجود دارد، باید قبلاً ثبت شده باشد.
    if (!commit->getSecondParentCommitId().empty() &&
        !commits.contains(commit->getSecondParentCommitId())) {
        return false;
    }

    if (!commits.insert(commitId, commit)) {
        return false;
    }

    // ثبت کامیت در تاریخچه شاخه
    if (!branches.addCommit(branchName, commitId)) {
        commits.remove(commitId);
        return false;
    }

    // به‌روزرسانی آخرین کامیت شاخه
    if (!refs.updateRef(branchName, commitId)) {
        return false;
    }

    return true;
}

Commit* Repository::getCommit(const string& commitId) const {
    if (!commits.contains(commitId)) {
        return nullptr;
    }

    return commits.search(commitId);
}

bool Repository::hasCommit(const string& commitId) const {
    return commits.contains(commitId);
}

bool Repository::createBranch(
    const string& branchName,
    const string& parentBranchName,
    const string& forkCommitId
) {
    if (branchName.empty() ||
        refs.contains(branchName) ||
        branches.contains(branchName) ||
        !commits.contains(forkCommitId)) {
        return false;
    }

    if (!branches.createBranch(
        branchName,
        parentBranchName,
        forkCommitId
    )) {
        return false;
    }

    if (!refs.addRef(branchName, forkCommitId)) {
        return false;
    }

    return true;
}

bool Repository::checkoutBranch(const string& branchName) {
    if (!branches.contains(branchName) ||
        !refs.contains(branchName)) {
        return false;
    }

    currentBranchName = branchName;
    detachedHead = false;
    detachedCommitId = "";

    return true;
}

bool Repository::checkoutCommit(const string& commitId) {
    if (!commits.contains(commitId)) {
        return false;
    }

    detachedHead = true;
    detachedCommitId = commitId;
    currentBranchName = "";
    return true;
}

bool Repository::isDetachedHead() const {
    return detachedHead;
}

bool Repository::getHeadCommitId(
    const string& branchName,
    string& commitId
) const {
    return refs.getRef(branchName, commitId);
}

Commit* Repository::getHeadCommit(
    const string& branchName
) const {
    string commitId;

    if (!refs.getRef(branchName, commitId) ||
        commitId.empty()) {
        return nullptr;
    }

    return getCommit(commitId);
}

Commit* Repository::getCurrentCommit() const {
    if (detachedHead) {
        return getCommit(detachedCommitId);
    }

    if (currentBranchName.empty()) {
        return nullptr;
    }

    return getHeadCommit(currentBranchName);
}

const string& Repository::getCurrentBranchName() const {
    return currentBranchName;
}

bool Repository::hasBranch(const string& branchName) const {
    return branches.contains(branchName) &&
        refs.contains(branchName);
}

int Repository::getCommitCount() const {
    return commits.size();
}

int Repository::getBranchCount() const {
    return branches.size();
}

bool Repository::isEmpty() const {
    return commits.isEmpty();
}

StagingArea& Repository::getStagingArea() {
    return stagingArea;
}

const StagingArea& Repository::getStagingArea() const {
    return stagingArea;
}


int Repository::getBranchCommitCount(
    const string& branchName
) const {
    return branches.getCommitCount(branchName);
}

bool Repository::copyBranchCommitHistory(
    const string& branchName,
    string* output,
    int outputCapacity
) const {
    return branches.copyCommitHistory(
        branchName,
        output,
        outputCapacity
    );
}

bool Repository::getBranchParent(
    const string& branchName,
    string& parentName
) const {
    return branches.getParent(branchName, parentName);
}

bool Repository::getBranchForkCommitId(
    const string& branchName,
    string& forkCommitId
) const {
    return branches.getForkCommitId(
        branchName,
        forkCommitId
    );
}

void Repository::copyAllCommits(Commit** output) const {
    commits.copyInOrder(output);
}

void Repository::copyBranchNames(string* output) const {
    branches.copyBranchNames(output);
}