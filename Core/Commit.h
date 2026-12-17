
#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <ctime>

#include "../DataStructures/AVLTree.h"
#include "TrackedFile.h"

using namespace std;

class Commit {
private:
    string id;
    string message;

    string authorName;
    string authorEmail;

    time_t timestamp;

    string parentCommitId;
    string secondParentCommitId;

    AVLTree<string, TrackedFile> files;

public:
    Commit(
        const string& id,
        const string& message,
        const string& authorName,
        const string& authorEmail,
        const string& parentCommitId = "",
        const string& secondParentCommitId = "",
        time_t timestamp = time(nullptr)
    );

    Commit(const Commit& other) = delete;
    Commit& operator=(const Commit& other) = delete;

    const string& getId() const;
    const string& getMessage() const;
    const string& getAuthorName() const;
    const string& getAuthorEmail() const;

    time_t getTimestamp() const;

    const string& getParentCommitId() const;
    const string& getSecondParentCommitId() const;

    // File operations
    bool addFile(const TrackedFile& file);
    bool updateFile(const TrackedFile& file);
    bool removeFile(const string& path);

    bool hasFile(const string& path) const;
    bool getFile(const string& path, TrackedFile& output) const;

    int getFileCount() const;
    bool isEmpty() const;

    AVLTree<string, TrackedFile>& getFiles();
    const AVLTree<string, TrackedFile>& getFiles() const;
};

#endif
