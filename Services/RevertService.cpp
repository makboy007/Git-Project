#include "RevertService.h"
#include "../Exceptions/VcsException.h"

RevertService::RevertService(
    RepositoryService& repositoryService,
    WorkspaceService& workspaceService,
    StagingService& stagingService,
    CommitService& commitService,
    ConfigService& configService
)
    : repositoryService(repositoryService),
      workspaceService(workspaceService),
      stagingService(stagingService),
      commitService(commitService),
      configService(configService) {
}

bool RevertService::loadFileVersion(
    const Commit* commit,
    const std::string& path,
    std::string& content
) const {
    content.clear();
    if (commit == nullptr || !commit->hasFile(path)) return false;

    TrackedFile file;
    if (!commit->getFile(path, file)) return false;

    std::string sourceId = file.getSourceCommitId();
    if (sourceId.empty()) sourceId = commit->getId();

    return repositoryService.loadFileContent(sourceId, path, content);
}

bool RevertService::revert(
    const std::string& commitId,
    std::string& newCommitId
) {
    newCommitId.clear();

    if (commitId.empty())
        throw InvalidArgumentException("Commit ID cannot be empty.");

    if (repositoryService.isDetachedHead())
        throw RepositoryException("Revert is not allowed in Detached HEAD.");

    if (repositoryService.hasActiveMerge())
        throw MergeException("Cannot revert while a merge is active.");

    if (!configService.hasRegisteredUser())
        throw RepositoryException("Register author information before reverting.");

    if (stagingService.hasStagedChanges())
        throw WorkingTreeException("Staging Area must be clean before revert.");

    MyArrayList<WorkspaceFileStatus> changes;
    if (!workspaceService.getChangedFiles(changes))
        throw WorkingTreeException("Could not inspect Working Area.");
    if (!changes.isEmpty())
        throw WorkingTreeException("Working Area must be completely clean before revert.");

    Commit* head = repositoryService.getCurrentCommit();
    Commit* target = repositoryService.getCommit(commitId);
    if (head == nullptr || target == nullptr)
        throw CommitException("Commit was not found.");

    // The target must be an ancestor of HEAD on the first-parent chain.
    bool isAncestor = false;
    Commit* cursor = head;
    int visited = 0;
    while (cursor != nullptr) {
        if (cursor->getId() == commitId) {
            isAncestor = true;
            break;
        }
        const std::string& parentId = cursor->getParentCommitId();
        if (parentId.empty()) break;
        cursor = repositoryService.getCommit(parentId);
        if (++visited > 1000000) break;
    }
    if (!isAncestor)
        throw CommitException("Commit is not in the current branch history.");

    Commit* parent = nullptr;
    if (!target->getParentCommitId().empty()) {
        parent = repositoryService.getCommit(target->getParentCommitId());
        if (parent == nullptr)
            throw CommitException("Parent commit could not be loaded.");
    }

    const int targetCount = target->getFileCount();
    const int parentCount = parent == nullptr ? 0 : parent->getFileCount();
    const int maxPaths = targetCount + parentCount;

    std::string* paths = maxPaths > 0 ? new std::string[maxPaths] : nullptr;
    std::string* restoreContents = maxPaths > 0 ? new std::string[maxPaths] : nullptr;
    bool* shouldExist = maxPaths > 0 ? new bool[maxPaths] : nullptr;
    int pathCount = 0;

    if (targetCount > 0) {
        std::string* targetPaths = new std::string[targetCount];
        TrackedFile* targetFiles = new TrackedFile[targetCount];
        target->getFiles().copyInOrder(targetPaths, targetFiles);
        for (int i = 0; i < targetCount; ++i) paths[pathCount++] = targetPaths[i];
        delete[] targetPaths;
        delete[] targetFiles;
    }

    if (parentCount > 0) {
        std::string* parentPaths = new std::string[parentCount];
        TrackedFile* parentFiles = new TrackedFile[parentCount];
        parent->getFiles().copyInOrder(parentPaths, parentFiles);
        for (int i = 0; i < parentCount; ++i) {
            bool found = false;
            for (int j = 0; j < pathCount; ++j)
                if (paths[j] == parentPaths[i]) found = true;
            if (!found) paths[pathCount++] = parentPaths[i];
        }
        delete[] parentPaths;
        delete[] parentFiles;
    }

    // Only files changed by the target commit are candidates.
    int actionCount = 0;
    for (int i = 0; i < pathCount; ++i) {
        const std::string& path = paths[i];
        bool inTarget = target->hasFile(path);
        bool inParent = parent != nullptr && parent->hasFile(path);
        bool changedByTarget = (inTarget != inParent);
        std::string targetHash, parentHash;
        if (inTarget && inParent) {
            TrackedFile tf, pf;
            target->getFile(path, tf);
            parent->getFile(path, pf);
            targetHash = tf.getContentHash();
            parentHash = pf.getContentHash();
            changedByTarget = targetHash != parentHash;
        }
        if (!changedByTarget) continue;

        bool inHead = head->hasFile(path);
        if (inHead != inTarget) {
            delete[] paths; delete[] restoreContents; delete[] shouldExist;
            throw WorkingTreeException("A reverted file has changed after the target commit.");
        }
        if (inHead && inTarget) {
            TrackedFile hf, tf;
            head->getFile(path, hf);
            target->getFile(path, tf);
            if (hf.getContentHash() != tf.getContentHash()) {
                delete[] paths; delete[] restoreContents; delete[] shouldExist;
                throw WorkingTreeException("A reverted file has changed after the target commit.");
            }
        }

        shouldExist[actionCount] = inParent;
        if (inParent && !loadFileVersion(parent, path, restoreContents[actionCount])) {
            delete[] paths; delete[] restoreContents; delete[] shouldExist;
            throw StorageException("Could not read the parent version of a reverted file.");
        }
        paths[actionCount] = path;
        ++actionCount;
    }

    if (actionCount == 0) {
        delete[] paths; delete[] restoreContents; delete[] shouldExist;
        throw CommitException("The selected commit has no file changes to revert.");
    }

    // Apply the inverse changes, then stage them for a normal new commit.
    for (int i = 0; i < actionCount; ++i) {
        bool success = shouldExist[i]
            ? workspaceService.writeFileContent(paths[i], restoreContents[i])
            : workspaceService.deleteWorkspaceFile(paths[i]);
        if (!success) {
            delete[] paths; delete[] restoreContents; delete[] shouldExist;
            throw StorageException("Failed to update a workspace file during revert.");
        }
    }

    for (int i = 0; i < actionCount; ++i) {
        bool success = shouldExist[i]
            ? stagingService.addFile(paths[i])
            : stagingService.stageDeletedFile(paths[i]);
        if (!success) {
            delete[] paths; delete[] restoreContents; delete[] shouldExist;
            throw StorageException("Failed to stage reverted files.");
        }
    }

    std::string message = "Revert \"" + target->getMessage() + "\"";
    bool committed = commitService.createCommit(
        message,
        configService.getAuthorName(),
        configService.getAuthorEmail(),
        newCommitId
    );

    delete[] paths;
    delete[] restoreContents;
    delete[] shouldExist;

    if (!committed)
        throw CommitException("Failed to create the revert commit.");

    return true;
}
