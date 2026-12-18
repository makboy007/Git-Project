
#include "Branch.h"

Branch::Branch(const string& name, const string& headCommitId) {
    this->name = name;
    this->headCommitId = headCommitId;
}

const string& Branch::getName() const {
    return name;
}

const string& Branch::getHeadCommitId() const {
    return headCommitId;
}

void Branch::setHeadCommitId(const string& commitId) {
    headCommitId = commitId;
}

bool Branch::hasCommit() const {
    return !headCommitId.empty();
}
