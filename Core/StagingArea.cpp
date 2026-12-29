#include "StagingArea.h"

StagingArea::StagingArea() {}


bool StagingArea::addEntry(
    const string& path,
    ChangeType type,
    const string& contentHash
) {
    StagingEntry entry(type, contentHash);

    if (stagedFiles.contains(path)) {
        return stagedFiles.update(path, entry);
    }

    return stagedFiles.insert(path, entry);
}


bool StagingArea::removeEntry(const string& path) {
    return stagedFiles.remove(path);
}


bool StagingArea::hasEntry(const string& path) const {
    return stagedFiles.contains(path);
}


bool StagingArea::getEntry(
    const string& path,
    StagingEntry& entry
) const {
    if (!stagedFiles.contains(path)) {
        return false;
    }

    entry = stagedFiles.search(path);
    return true;
}


int StagingArea::getEntryCount() const {
    return stagedFiles.size();
}


bool StagingArea::isEmpty() const {
    return stagedFiles.isEmpty();
}


void StagingArea::clear() {
    stagedFiles.clear();
}

AVLTree<string, StagingEntry>&
StagingArea::getEntries() {
    return stagedFiles;
}

const AVLTree<string, StagingEntry>&
StagingArea::getEntries() const {
    return stagedFiles;
}