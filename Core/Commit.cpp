
#include "Commit.h"

Commit::Commit(
    const string& id,
    const string& message,
    const string& authorName,
    const string& authorEmail,
    const string& parentCommitId,
    const string& secondParentCommitId,
    time_t timestamp
) {
    this->id = id;
    this->message = message;
    this->authorName = authorName;
    this->authorEmail = authorEmail;
    this->parentCommitId = parentCommitId;
    this->secondParentCommitId = secondParentCommitId;
    this->timestamp = timestamp;
}

const string& Commit::getId() const {
    return id;
}

const string& Commit::getMessage() const {
    return message;
}

const string& Commit::getAuthorName() const {
    return authorName;
}

const string& Commit::getAuthorEmail() const {
    return authorEmail;
}

time_t Commit::getTimestamp() const {
    return timestamp;
}

const string& Commit::getParentCommitId() const {
    return parentCommitId;
}

const string& Commit::getSecondParentCommitId() const {
    return secondParentCommitId;
}

// File operations

bool Commit::addFile(const TrackedFile& file) {
    return files.insert(file.getPath(), file);
}

bool Commit::updateFile(const TrackedFile& file) {
    return files.update(file.getPath(), file);
}

bool Commit::removeFile(const string& path) {
    return files.remove(path);
}

bool Commit::hasFile(const string& path) const {
    return files.contains(path);
}

bool Commit::getFile(
    const string& path,
    TrackedFile& output
) const {
    if (!files.contains(path)) {
        return false;
    }

    output = files.search(path);
    return true;
}

int Commit::getFileCount() const {
    return files.size();
}

bool Commit::isEmpty() const {
    return files.isEmpty();
}

AVLTree<string, TrackedFile>& Commit::getFiles() {
    return files;
}

const AVLTree<string, TrackedFile>& Commit::getFiles() const {
    return files;
}
