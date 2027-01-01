
#include "HistoryService.h"
#include <ctime>

HistoryService::HistoryService(Repository& repository)
    : repository(repository) {
}


// --------------------------------------------------
// Print Commit Summary
// --------------------------------------------------

void HistoryService::printCommitSummary(
    const Commit& commit,
    ostream& output
) const {

    time_t timestamp = commit.getTimestamp();

    char dateBuffer[26];

#ifdef _MSC_VER
    ctime_s(dateBuffer, sizeof(dateBuffer), &timestamp);
#else
    ctime_r(&timestamp, dateBuffer);
#endif

    output << "Commit: " << commit.getId() << endl;

    output << "Author: " << commit.getAuthorName()
        << " <" << commit.getAuthorEmail() << ">" << endl;

    output << "Date: " << dateBuffer;

    output << "Message: " << commit.getMessage() << endl;
}


// --------------------------------------------------
// Count Keyword Occurrences
// --------------------------------------------------

int HistoryService::countOccurrences(
    const string& text,
    const string& keyword
) const {

    if (keyword.empty()) {
        return 0;
    }

    int count = 0;
    size_t position = 0;

    while (true) {

        position = text.find(keyword, position);

        if (position == string::npos) {
            break;
        }

        count++;

        position += keyword.length();
    }

    return count;
}


// --------------------------------------------------
// Git Log
// --------------------------------------------------

bool HistoryService::showLog(ostream& output) const {

    if (repository.isEmpty()) {
        output << "No commits yet." << endl;
        return true;
    }

    string branchName = repository.getCurrentBranchName();

    if (branchName.empty()) {
        return false;
    }

    bool firstBranch = true;
    bool foundForkCommit = false;

    string stopCommitId = "";

    while (!branchName.empty()) {

        int count = repository.getBranchCommitCount(branchName);

        if (count < 0) {
            return false;
        }

        if (count > 0) {

            string* history = new string[count];

            if (!repository.copyBranchCommitHistory(
                branchName,
                history,
                count
            )) {
                delete[] history;
                return false;
            }

            foundForkCommit = false;

            for (int i = 0; i < count; i++) {

                Commit* commit = repository.getCommit(history[i]);

                if (commit != nullptr) {
                    printCommitSummary(*commit, output);
                    output << endl;
                }

                // کامیت انشعاب هم نمایش داده می‌شود.
                if (!firstBranch &&
                    history[i] == stopCommitId) {

                    foundForkCommit = true;
                    break;
                }
            }

            delete[] history;

            if (!firstBranch && foundForkCommit) {
                break;
            }
        }

        firstBranch = false;

        string parentName;
        string forkCommitId;

        if (!repository.getBranchParent(branchName, parentName) ||
            parentName.empty()) {
            break;
        }

        if (!repository.getBranchForkCommitId(
            branchName,
            forkCommitId
        )) {
            return false;
        }

        stopCommitId = forkCommitId;
        branchName = parentName;
    }

    return true;
}

// --------------------------------------------------
// Git Show
// --------------------------------------------------

bool HistoryService::showCommit(
    const string& commitId,
    ostream& output
) const {

    Commit* commit = repository.getCommit(commitId);

    if (commit == nullptr) {
        output << "Commit not found." << endl;
        return false;
    }

    printCommitSummary(*commit, output);

    output << endl;
    output << "Parent: "
        << (commit->getParentCommitId().empty()
            ? "None"
            : commit->getParentCommitId())
        << endl;

    if (!commit->getSecondParentCommitId().empty()) {
        output << "Second Parent: "
            << commit->getSecondParentCommitId()
            << endl;
    }

    output << endl;

    // نمایش فایل‌های موجود در کامیت فعلی
    int fileCount = commit->getFileCount();

    output << "Changed files:" << endl;

    if (fileCount > 0) {

        string* paths = new string[fileCount];
        TrackedFile* files = new TrackedFile[fileCount];

        commit->getFiles().copyInOrder(paths, files);

        bool hasChangedFile = false;

        for (int i = 0; i < fileCount; i++) {

            if (files[i].hasPhysicalCopy()) {

                output << "  Modified/Added: "
                    << paths[i] << endl;

                hasChangedFile = true;
            }
        }

        if (!hasChangedFile) {
            output << "  No changed files." << endl;
        }

        delete[] paths;
        delete[] files;
    }
    else {
        output << "  No changed files." << endl;
    }

    // پیدا کردن فایل‌های حذف‌شده نسبت به کامیت والد
    output << endl;
    output << "Deleted files:" << endl;

    string parentId = commit->getParentCommitId();

    if (parentId.empty()) {
        output << "  No deleted files." << endl;
        return true;
    }

    Commit* parentCommit = repository.getCommit(parentId);

    if (parentCommit == nullptr) {
        output << "  Parent commit not found." << endl;
        return false;
    }

    int parentFileCount = parentCommit->getFileCount();

    if (parentFileCount == 0) {
        output << "  No deleted files." << endl;
        return true;
    }

    string* parentPaths = new string[parentFileCount];
    TrackedFile* parentFiles = new TrackedFile[parentFileCount];

    parentCommit->getFiles().copyInOrder(
        parentPaths,
        parentFiles
    );

    bool hasDeletedFile = false;

    for (int i = 0; i < parentFileCount; i++) {

        if (!commit->hasFile(parentPaths[i])) {

            output << "  Deleted: "
                << parentPaths[i] << endl;

            hasDeletedFile = true;
        }
    }

    if (!hasDeletedFile) {
        output << "  No deleted files." << endl;
    }

    delete[] parentPaths;
    delete[] parentFiles;

    return true;
}


// --------------------------------------------------
// Git Search
// --------------------------------------------------

bool HistoryService::searchCommits(
    const string& keyword,
    ostream& output
) const {

    if (keyword.empty()) {
        output << "Keyword cannot be empty." << endl;
        return false;
    }

    int commitCount = repository.getCommitCount();

    if (commitCount == 0) {
        output << "No commits found." << endl;
        return true;
    }

    Commit** commits = new Commit * [commitCount];

    repository.copyAllCommits(commits);

    MyPriorityQueue results;

    for (int i = 0; i < commitCount; i++) {

        if (commits[i] == nullptr) {
            continue;
        }

        int score = countOccurrences(
            commits[i]->getMessage(),
            keyword
        );

        if (score > 0) {

            results.push(
                commits[i]->getId(),
                score,
                static_cast<int>(commits[i]->getTimestamp())
            );
        }
    }

    delete[] commits;

    if (results.isEmpty()) {
        output << "No matching commits found." << endl;
        return true;
    }

    output << "Search results for: "
        << keyword << endl << endl;

    MyPriorityQueue::Item item;

    while (results.top(item)) {

        Commit* commit = repository.getCommit(item.commitId);

        if (commit != nullptr) {

            output << "Score: " << item.score << endl;

            printCommitSummary(*commit, output);

            output << endl;
        }

        results.pop();
    }

    return true;
}
