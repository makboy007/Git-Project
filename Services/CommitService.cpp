
#include "CommitService.h"

#include <ctime>

CommitService::CommitService(
    Repository& repository,
    RepositoryService& repositoryService,
    StagingService& stagingService
)
    : repository(repository),
    repositoryService(repositoryService),
    stagingService(stagingService) {
}


// --------------------------------------------------
// Create Commit
// --------------------------------------------------

bool CommitService::createCommit(
    const std::string& message,
    const std::string& authorName,
    const std::string& authorEmail,
    std::string& createdCommitId
) {

    createdCommitId = "";

    // 1. Validate input
    if (message.empty() || authorName.empty()) {
        return false;
    }

    // 2. Check Staging Area
    if (!stagingService.hasStagedChanges()) {
        return false;
    }

    // 3. Get staged files
    MyArrayList<StagedFileStatus> stagedFiles;

    if (!stagingService.getStagedFiles(stagedFiles)) {
        return false;
    }

    // 4. Get current commit
    Commit* parentCommit = repository.getCurrentCommit();

    std::string parentCommitId = "";

    if (parentCommit != nullptr) {
        parentCommitId = parentCommit->getId();
    }

    // 5. Create temporary Commit
    // Its ID is not important yet.
    // Hasher calculates ID from its metadata and files.

    time_t timestamp = time(nullptr);

    Commit candidate(
        "",
        message,
        authorName,
        authorEmail,
        parentCommitId,
        "",
        timestamp
    );

    // 6. Copy files from previous Commit
    if (parentCommit != nullptr) {

        int fileCount = parentCommit->getFileCount();

        if (fileCount > 0) {

            std::string* paths = new std::string[fileCount];
            TrackedFile* files = new TrackedFile[fileCount];

            parentCommit->getFiles().copyInOrder(
                paths,
                files
            );

            for (int i = 0; i < fileCount; i++) {

                // If this file has a physical copy in the parent,
                // the new Commit refers to the parent Commit.
                if (files[i].hasPhysicalCopy()) {

                    files[i].setSourceCommitId(
                        parentCommitId
                    );
                }

                candidate.addFile(files[i]);
            }

            delete[] paths;
            delete[] files;
        }
    }

    // 7. Apply staged changes
    for (int i = 0; i < stagedFiles.size(); i++) {

        StagedFileStatus stagedFile = stagedFiles.get(i);

        if (stagedFile.changeType != ChangeType::DELETED) {
            std::string currentContent;
            if (!stagingService.readStagedFileContent(
                    stagedFile.path, currentContent) ||
                Hasher::hashBlob(currentContent) != stagedFile.contentHash) {
                return false;
            }
        }

        switch (stagedFile.changeType) {

        case ChangeType::ADDED:
        case ChangeType::MODIFIED:
        {
            // Empty sourceCommitId means this is a new
            // physical version in this Commit.
            TrackedFile newFile(
                stagedFile.path,
                stagedFile.contentHash,
                ""
            );

            if (candidate.hasFile(stagedFile.path)) {

                candidate.updateFile(newFile);
            }
            else {

                candidate.addFile(newFile);
            }

            break;
        }

        case ChangeType::DELETED:

            candidate.removeFile(stagedFile.path);

            break;
        }
    }

    // 8. Generate Commit ID
    std::string commitId =
        Hasher::hashCommit(candidate);

    if (commitId.empty()) {
        return false;
    }

    // Store physical content only for added/modified files. Unchanged files
    // already point directly to the commit that owns their physical copy.
    for (int i = 0; i < stagedFiles.size(); ++i) {
        StagedFileStatus stagedFile = stagedFiles.get(i);
        if (stagedFile.changeType == ChangeType::DELETED) continue;

        std::string content;
        if (!stagingService.readStagedFileContent(stagedFile.path, content) ||
            Hasher::hashBlob(content) != stagedFile.contentHash ||
            !repositoryService.saveFileContent(commitId, stagedFile.path, content)) {
            repositoryService.removeCommitData(commitId);
            return false;
        }
    }

    // 9. Create final Commit with generated ID
    Commit* newCommit = new Commit(
        commitId,
        message,
        authorName,
        authorEmail,
        parentCommitId,
        "",
        timestamp
    );

    // Copy Snapshot files to final Commit
    int finalFileCount = candidate.getFileCount();

    if (finalFileCount > 0) {

        std::string* paths =
            new std::string[finalFileCount];

        TrackedFile* files =
            new TrackedFile[finalFileCount];

        candidate.getFiles().copyInOrder(
            paths,
            files
        );

        bool copySuccessful = true;

        for (int i = 0; i < finalFileCount; i++) {

            if (!newCommit->addFile(files[i])) {
                copySuccessful = false;
                break;
            }
        }

        delete[] paths;
        delete[] files;

        if (!copySuccessful) {
            delete newCommit;
            return false;
        }
    }

    // 10. Persist Commit
    bool saved = repositoryService.persistCommit(
        newCommit,
        repository.getCurrentBranchName()
    );

    if (!saved) {

        // Repository does not own the Commit
        // when persistence fails.
        delete newCommit;

        return false;
    }

    // 11. Clear Staging after successful Commit
    stagingService.clearStaging();

    createdCommitId = commitId;

    return true;
}
