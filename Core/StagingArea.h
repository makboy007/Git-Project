#ifndef STAGINGAREA_H
#define STAGINGAREA_H

#include <string>
#include "../DataStructures/AVLTree.h"

using namespace std;

enum class ChangeType {
    ADDED,
    MODIFIED,
    DELETED
};

struct StagingEntry {
    ChangeType changeType;
    string contentHash;

    StagingEntry()
        : changeType(ChangeType::ADDED), contentHash("") {
    }

    StagingEntry(ChangeType type, const string& hash)
        : changeType(type), contentHash(hash) {
    }
};

class StagingArea {
private:
    AVLTree<string, StagingEntry> stagedFiles;

public:
    StagingArea();

    bool addEntry(
        const string& path,
        ChangeType type,
        const string& contentHash
    );

    bool removeEntry(const string& path);

    bool hasEntry(const string& path) const;

    bool getEntry(
        const string& path,
        StagingEntry& entry
    ) const;

    int getEntryCount() const;

    bool isEmpty() const;

    void clear();

    AVLTree<string, StagingEntry>& getEntries();

    const AVLTree<string, StagingEntry>& getEntries() const;
};

#endif