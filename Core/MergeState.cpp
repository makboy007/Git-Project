#include "MergeState.h"

MergeState::MergeState() {
    sourceBranch = "";
    targetBranch = "";
    active = false;
}

bool MergeState::startMerge(
    const string& sourceBranch,
    const string& targetBranch
) {
    if (active ||
        sourceBranch.empty() ||
        targetBranch.empty() ||
        sourceBranch == targetBranch) {
        return false;
    }

    clear();

    this->sourceBranch = sourceBranch;
    this->targetBranch = targetBranch;
    active = true;

    return true;
}

bool MergeState::addConflict(const Conflict& conflict) {
    if (!active || conflict.getFilePath().empty()) {
        return false;
    }

    // جلوگیری از ثبت دوباره یک فایل
    for (int i = 0; i < conflicts.size(); i++) {
        if (conflicts[i].getFilePath() == conflict.getFilePath()) {
            return false;
        }
    }

    conflicts.add(conflict);

    return true;
}

Conflict MergeState::getConflict(int index) const {
    return conflicts.get(index);
}

// حل کردن تعارض با مسیر فایل
bool MergeState::resolveConflict(const string& filePath) {
    if (!active || filePath.empty()) {
        return false;
    }

    for (int i = 0; i < conflicts.size(); i++) {
        if (conflicts[i].getFilePath() == filePath) {
            conflicts[i].setResolved(true);
            return true;
        }
    }

    return false;
}

// بررسی وجود تعارض حل‌نشده
bool MergeState::hasUnresolvedConflicts() const {
    for (int i = 0; i < conflicts.size(); i++) {
        if (!conflicts[i].isResolved()) {
            return true;
        }
    }

    return false;
}

bool MergeState::isActive() const {
    return active;
}

bool MergeState::finishMerge() {
    if (!active || hasUnresolvedConflicts()) {
        return false;
    }

    active = false;

    return true;
}

void MergeState::clear() {
    sourceBranch = "";
    targetBranch = "";

    conflicts.clear();

    active = false;
}

const string& MergeState::getSourceBranch() const {
    return sourceBranch;
}

const string& MergeState::getTargetBranch() const {
    return targetBranch;
}

int MergeState::getConflictCount() const {
    return conflicts.size();
}