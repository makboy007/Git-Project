
#include "PullRequest.h"

PullRequest::PullRequest(
    int id,
    const string& title,
    const string& sourceBranch,
    const string& targetBranch,
    const string& status
) {
    this->id = id;
    this->title = title;
    this->sourceBranch = sourceBranch;
    this->targetBranch = targetBranch;
    this->status = status;
}

int PullRequest::getId() const {
    return id;
}

const string& PullRequest::getTitle() const {
    return title;
}

const string& PullRequest::getSourceBranch() const {
    return sourceBranch;
}

const string& PullRequest::getTargetBranch() const {
    return targetBranch;
}

const string& PullRequest::getStatus() const {
    return status;
}

void PullRequest::setStatus(const string& newStatus) {
    if (newStatus == "OPEN" ||
        newStatus == "REJECTED" ||
        newStatus == "MERGED") {
        status = newStatus;
    }
}
