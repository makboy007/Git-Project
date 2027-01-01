
#include "WorkspaceService.h"

#include "../Storage/FileManager.h"
#include "../Algorithms/Hasher.h"

#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

// --------------------------------------------------
// Constructor
// --------------------------------------------------

WorkspaceService::WorkspaceService(
    Repository& repository,
    const std::string& workspacePath
)
    : repository(repository),
    workspacePath(workspacePath) {
}

// --------------------------------------------------
// Validate relative path
// --------------------------------------------------

bool WorkspaceService::isValidRelativePath(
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
// Get file hash
// --------------------------------------------------

bool WorkspaceService::getFileHash(
    const std::string& relativePath,
    std::string& hash
) const {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    fs::path fullPath =
        fs::path(workspacePath) / fs::path(relativePath);

    if (!FileManager::isFile(fullPath.string())) {
        return false;
    }

    std::string content;

    if (!FileManager::readFile(
        fullPath.string(),
        content
    )) {
        return false;
    }

    hash = Hasher::hashBlob(content);

    return true;
}

// --------------------------------------------------
// Check whether a tracked file has changed
// --------------------------------------------------

bool WorkspaceService::isFileModified(
    const std::string& relativePath,
    bool& modified
) const {

    modified = false;

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    Commit* currentCommit = repository.getCurrentCommit();

    if (currentCommit == nullptr ||
        !currentCommit->hasFile(relativePath)) {
        return false;
    }

    fs::path fullPath =
        fs::path(workspacePath) / fs::path(relativePath);

    // A missing file is considered deleted.
    if (!FileManager::isFile(fullPath.string())) {
        modified = true;
        return true;
    }

    std::string currentHash;

    if (!getFileHash(relativePath, currentHash)) {
        return false;
    }

    TrackedFile trackedFile;

    if (!currentCommit->getFile(
        relativePath,
        trackedFile
    )) {
        return false;
    }

    modified =
        currentHash != trackedFile.getContentHash();

    return true;
}

// --------------------------------------------------
// Scan workspace
// --------------------------------------------------

bool WorkspaceService::scanWorkspace(
    MyArrayList<WorkspaceFileStatus>& results
) const {

    results.clear();

    if (workspacePath.empty() ||
        !FileManager::isDirectory(workspacePath)) {
        return false;
    }

    if (repository.getCurrentBranchName().empty()) {
        return false;
    }

    Commit* currentCommit = repository.getCurrentCommit();

    fs::path rootPath =
        fs::absolute(workspacePath).lexically_normal();

    std::error_code error;

    fs::recursive_directory_iterator iterator(
        rootPath,
        fs::directory_options::skip_permission_denied,
        error
    );

    fs::recursive_directory_iterator end;

    if (error) {
        return false;
    }

    // ----------------------------------------------
    // Find untracked and modified files
    // ----------------------------------------------

    while (iterator != end) {

        const fs::directory_entry& entry = *iterator;

        error.clear();

        if (entry.is_directory(error)) {

            if (error) {
                return false;
            }

            // Ignore internal MyGit directory.
            if (entry.path().filename() == ".mygit") {
                iterator.disable_recursion_pending();
            }
        }
        else if (entry.is_regular_file(error)) {

            if (error) {
                return false;
            }

            fs::path relativePath =
                entry.path().lexically_relative(rootPath);

            std::string path =
                relativePath.generic_string();

            std::string currentHash;

            if (!getFileHash(path, currentHash)) {
                return false;
            }

            // No previous commit: every file is untracked.
            if (currentCommit == nullptr) {

                results.add(
                    WorkspaceFileStatus(
                        path,
                        WorkspaceChangeType::UNTRACKED,
                        currentHash
                    )
                );
            }
            else if (!currentCommit->hasFile(path)) {

                // File does not exist in current commit.
                results.add(
                    WorkspaceFileStatus(
                        path,
                        WorkspaceChangeType::UNTRACKED,
                        currentHash
                    )
                );
            }
            else {

                TrackedFile trackedFile;

                if (!currentCommit->getFile(
                    path,
                    trackedFile
                )) {
                    return false;
                }

                // Compare current hash with committed hash.
                if (currentHash !=
                    trackedFile.getContentHash()) {

                    results.add(
                        WorkspaceFileStatus(
                            path,
                            WorkspaceChangeType::MODIFIED,
                            currentHash
                        )
                    );
                }
            }
        }
        else if (error) {
            return false;
        }

        iterator.increment(error);

        if (error) {
            return false;
        }
    }

    // ----------------------------------------------
    // Find deleted tracked files
    // ----------------------------------------------

    if (currentCommit != nullptr) {

        int trackedCount = currentCommit->getFileCount();

        if (trackedCount > 0) {

            std::string* keys =
                new std::string[trackedCount];

            TrackedFile* files =
                new TrackedFile[trackedCount];

            currentCommit->getFiles().copyInOrder(
                keys,
                files
            );

            for (int i = 0; i < trackedCount; i++) {

                fs::path fullPath =
                    fs::path(workspacePath) / fs::path(keys[i]);

                if (!FileManager::isFile(fullPath.string())) {

                    results.add(
                        WorkspaceFileStatus(
                            keys[i],
                            WorkspaceChangeType::DELETED
                        )
                    );
                }
            }

            delete[] keys;
            delete[] files;
        }
    }

    return true;
}

// --------------------------------------------------
// Get changed files
// --------------------------------------------------

bool WorkspaceService::getChangedFiles(
    MyArrayList<WorkspaceFileStatus>& results
) const {

    return scanWorkspace(results);
}




// --------------------------------------------------
// Write File Content
// --------------------------------------------------

bool WorkspaceService::writeFileContent(
    const std::string& relativePath,
    const std::string& content
) const {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    fs::path fullPath =
        fs::path(workspacePath) / fs::path(relativePath);

    try {

        fs::path root =
            fs::absolute(workspacePath).lexically_normal();

        fs::path normalized =
            fs::absolute(fullPath).lexically_normal();

        fs::path relative =
            normalized.lexically_relative(root);

        if (relative.empty() || relative.is_absolute()) {
            return false;
        }

        for (const fs::path& part : relative) {
            if (part == "..") {
                return false;
            }
        }

        if (!FileManager::createDirectories(
            fullPath.parent_path().string()
        )) {
            return false;
        }

        return FileManager::writeFile(
            fullPath.string(),
            content
        );
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}


// --------------------------------------------------
// Delete Workspace File
// --------------------------------------------------

bool WorkspaceService::deleteWorkspaceFile(
    const std::string& relativePath
) const {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    fs::path fullPath =
        fs::path(workspacePath) / fs::path(relativePath);

    if (!FileManager::isFile(fullPath.string())) {
        return true;
    }

    return FileManager::removeFile(fullPath.string());
}


void WorkspaceService::setWorkspacePath(const std::string& workspacePath) {
    this->workspacePath = workspacePath;
}
