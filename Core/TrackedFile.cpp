
#include "TrackedFile.h"

TrackedFile::TrackedFile() {
    path = "";
    contentHash = "";
    sourceCommitId = "";
}

TrackedFile::TrackedFile(
    const std::string& path,
    const std::string& contentHash,
    const std::string& sourceCommitId
) {
    this->path = path;
    this->contentHash = contentHash;
    this->sourceCommitId = sourceCommitId;
}

const std::string& TrackedFile::getPath() const {
    return path;
}

const std::string& TrackedFile::getContentHash() const {
    return contentHash;
}

const std::string& TrackedFile::getSourceCommitId() const {
    return sourceCommitId;
}

void TrackedFile::setPath(const std::string& path) {
    this->path = path;
}

void TrackedFile::setContentHash(const std::string& hash) {
    contentHash = hash;
}

void TrackedFile::setSourceCommitId(const std::string& commitId) {
    sourceCommitId = commitId;
}

bool TrackedFile::hasPhysicalCopy() const {
    return sourceCommitId.empty();
}
