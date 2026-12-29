
#include "StagingService.h"

#include "../Storage/FileManager.h"

#include <filesystem>

namespace fs = std::filesystem;

StagingService::StagingService(
    Repository& repository,
    WorkspaceService& workspaceService,
    const std::string& workspacePath
)
    : repository(repository),
    workspaceService(workspaceService),
    workspacePath(workspacePath) {
}

// --------------------------------------------------
// Validate relative path
// --------------------------------------------------

bool StagingService::isValidRelativePath(
    const std::string& path
) const {

    if (path.empty()) {
        return false;
    }

    fs::path filePath(path);

    if (filePath.is_absolute() ||
        filePath.has_root_name() ||
        filePath.has_root_directory()) {
        return false;
    }

    for (const fs::path& part : filePath) {

        if (part == "..") {
            return false;
        }
    }

    return true;
}

// --------------------------------------------------
// Add one file to Staging
// --------------------------------------------------

bool StagingService::addFile(
    const std::string& relativePath
) {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    std::string contentHash;

    if (!workspaceService.getFileHash(
        relativePath,
        contentHash
    )) {
        return false;
    }

    Commit* currentCommit =
        repository.getCurrentCommit();

    ChangeType type = ChangeType::ADDED;

    if (currentCommit != nullptr &&
        currentCommit->hasFile(relativePath)) {

        type = ChangeType::MODIFIED;
    }

    return repository.getStagingArea().addEntry(
        relativePath,
        type,
        contentHash
    );
}

// --------------------------------------------------
// Add all workspace changes to Staging
// --------------------------------------------------

bool StagingService::addAll() {

    MyArrayList<WorkspaceFileStatus> changedFiles;

    if (!workspaceService.scanWorkspace(changedFiles)) {
        return false;
    }

    for (int i = 0; i < changedFiles.size(); i++) {

        WorkspaceFileStatus file = changedFiles.get(i);

        bool success = false;

        switch (file.changeType) {

        case WorkspaceChangeType::UNTRACKED:

            success = repository.getStagingArea().addEntry(
                file.path,
                ChangeType::ADDED,
                file.contentHash
            );

            break;

        case WorkspaceChangeType::MODIFIED:

            success = repository.getStagingArea().addEntry(
                file.path,
                ChangeType::MODIFIED,
                file.contentHash
            );

            break;

        case WorkspaceChangeType::DELETED:

            success = stageDeletedFile(file.path);

            break;
        }

        if (!success) {
            return false;
        }
    }

    return true;
}

// --------------------------------------------------
// Stage deleted file
// --------------------------------------------------

bool StagingService::stageDeletedFile(
    const std::string& relativePath
) {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    Commit* currentCommit =
        repository.getCurrentCommit();

    // The file must exist in the previous commit.
    if (currentCommit == nullptr ||
        !currentCommit->hasFile(relativePath)) {
        return false;
    }

    fs::path fullPath =
        fs::path(workspacePath) / fs::path(relativePath);

    // The file must actually be absent from Workspace.
    if (FileManager::isFile(fullPath.string())) {
        return false;
    }

    return repository.getStagingArea().addEntry(
        relativePath,
        ChangeType::DELETED,
        ""
    );
}

// --------------------------------------------------
// Remove file from Staging
// --------------------------------------------------

bool StagingService::removeFile(
    const std::string& relativePath
) {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    return repository.getStagingArea().removeEntry(
        relativePath
    );
}

// --------------------------------------------------
// Clear Staging Area
// --------------------------------------------------

void StagingService::clearStaging() {

    repository.getStagingArea().clear();
}

// --------------------------------------------------
// Get staged files
// --------------------------------------------------

bool StagingService::getStagedFiles(
    MyArrayList<StagedFileStatus>& results
) const {

    results.clear();

    const StagingArea& staging =
        repository.getStagingArea();

    int count = staging.getEntryCount();

    if (count == 0) {
        return true;
    }

    std::string* keys = new std::string[count];
    StagingEntry* entries = new StagingEntry[count];

    staging.getEntries().copyInOrder(
        keys,
        entries
    );

    for (int i = 0; i < count; i++) {

        results.add(
            StagedFileStatus(
                keys[i],
                entries[i].changeType,
                entries[i].contentHash
            )
        );
    }

    delete[] keys;
    delete[] entries;

    return true;
}

// --------------------------------------------------
// Check whether Staging contains changes
// --------------------------------------------------

bool StagingService::hasStagedChanges() const {

    return !repository.getStagingArea().isEmpty();
}


// --------------------------------------------------
// Read staged file content
// --------------------------------------------------

bool StagingService::readStagedFileContent(
    const std::string& relativePath,
    std::string& content
) const {
    content.clear();
    if (!isValidRelativePath(relativePath)) return false;

    StagingEntry entry;
    if (!repository.getStagingArea().getEntry(relativePath, entry) ||
        entry.changeType == ChangeType::DELETED) return false;

    fs::path fullPath = fs::path(workspacePath) / fs::path(relativePath);
    return FileManager::readFile(fullPath.string(), content);
}
