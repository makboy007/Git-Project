
#include "StagingService.h"
#include "RepositoryService.h"
#include <sstream>
#include <iomanip>

#include "../Storage/FileManager.h"

#include <filesystem>

#include "../Storage/FileManager.h"

namespace fs = std::filesystem;

StagingService::StagingService(
    Repository& repository,
    WorkspaceService& workspaceService,
    RepositoryService& repositoryService,
    const std::string& workspacePath
)
    : repository(repository),
    workspaceService(workspaceService),
    repositoryService(repositoryService),
    workspacePath(workspacePath) {
}

// --------------------------------------------------
// Save current Staging Area
// --------------------------------------------------

bool StagingService::saveCurrentStaging() const {
    const StagingArea& staging = repository.getStagingArea();
    const int count = staging.getEntryCount();

    std::string* paths = count > 0 ? new std::string[count] : nullptr;
    StagingEntry* entries = count > 0 ? new StagingEntry[count] : nullptr;

    if (count > 0) {
        staging.getEntries().copyInOrder(paths, entries);
    }

    std::ostringstream output;
    for (int i = 0; i < count; ++i) {
        output << static_cast<int>(entries[i].changeType) << ' '
               << std::quoted(entries[i].contentHash) << ' '
               << std::quoted(paths[i]) << '\n';
    }

    delete[] paths;
    delete[] entries;
    return repositoryService.saveStagingData(output.str());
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

    Commit* currentCommit =
        repository.getCurrentCommit();

    // بررسی وجود فایل در آخرین Commit
    bool isTracked =
        currentCommit != nullptr &&
        currentCommit->hasFile(relativePath);

    std::string contentHash;

    // اگر فایل در Workspace وجود نداشت،
    // بررسی می‌کنیم که آیا حذف شده است یا خیر.
    if (!workspaceService.getFileHash(
        relativePath,
        contentHash
    )) {

        if (isTracked) {
            return stageDeletedFile(relativePath);
        }

        return false;
    }

    ChangeType type = ChangeType::ADDED;

    if (isTracked) {
        type = ChangeType::MODIFIED;
    }

    if (!repository.getStagingArea().addEntry(
        relativePath,
        type,
        contentHash
    )) {
        return false;
    }

    return saveCurrentStaging();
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

    return saveCurrentStaging();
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

    if (!repository.getStagingArea().addEntry(
        relativePath, ChangeType::DELETED, "")) {
        return false;
    }

    return saveCurrentStaging();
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

    if (!repository.getStagingArea().removeEntry(relativePath)) {
        return false;
    }

    return saveCurrentStaging();
}

// --------------------------------------------------
// Clear Staging Area
// --------------------------------------------------

void StagingService::clearStaging() {

    repository.getStagingArea().clear();
    saveCurrentStaging();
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

// --------------------------------------------------
// Remove tracked file from Workspace and Stage deletion
// --------------------------------------------------

bool StagingService::removeTrackedFile(
    const std::string& relativePath
) {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    Commit* currentCommit =
        repository.getCurrentCommit();

    StagingEntry stagedEntry;
    bool isStaged =
        repository.getStagingArea().getEntry(
            relativePath,
            stagedEntry
        );

    bool isTracked =
        currentCommit != nullptr &&
        currentCommit->hasFile(relativePath);

    // فایل باید در آخرین Commit یا در Staging وجود داشته باشد.
    if (!isTracked &&
        (!isStaged ||
            stagedEntry.changeType != ChangeType::ADDED)) {
        return false;
    }

    // فایل حذف‌شده یا فایلی که دیگر در Workspace نیست،
    // قابل حذف مجدد نیست.
    if (isStaged &&
        stagedEntry.changeType == ChangeType::DELETED) {
        return false;
    }

    std::filesystem::path fullPath =
        std::filesystem::path(workspacePath) /
        std::filesystem::path(relativePath);

    if (!FileManager::isFile(fullPath.string())) {
        return false;
    }

    // ابتدا فایل فیزیکی حذف می‌شود.
    if (!FileManager::removeFile(fullPath.string())) {
        return false;
    }

    // اگر فایل جدید بوده و هنوز Commit نشده،
    // فقط از Staging حذف می‌شود.
    if (!isTracked) {
        return removeFile(relativePath);
    }

    // اگر فایل در آخرین Commit وجود داشته،
    // حذف آن در Staging ثبت می‌شود.
    return stageDeletedFile(relativePath);
}


// --------------------------------------------------
// Get tracked files
// --------------------------------------------------

bool StagingService::getTrackedFiles(
    MyArrayList<std::string>& results
) const {

    results.clear();

    Commit* currentCommit =
        repository.getCurrentCommit();

    // ابتدا فایل‌های آخرین Commit را اضافه می‌کنیم.
    if (currentCommit != nullptr) {

        int count = currentCommit->getFileCount();

        if (count > 0) {

            std::string* keys = new std::string[count];

            currentCommit->getFiles().copyInOrder(
                keys,
                nullptr
            );

            for (int i = 0; i < count; i++) {
                results.add(keys[i]);
            }

            delete[] keys;
        }
    }

    // سپس فایل‌های Staging را بررسی می‌کنیم.
    MyArrayList<StagedFileStatus> stagedFiles;

    if (!getStagedFiles(stagedFiles)) {
        results.clear();
        return false;
    }

    for (int i = 0; i < stagedFiles.size(); i++) {

        StagedFileStatus file =
            stagedFiles.get(i);

        // فایل‌هایی که حذفشان Stage شده نباید نمایش داده شوند.
        if (file.changeType == ChangeType::DELETED) {
            results.remove(file.path);
            continue;
        }

        // فایل‌های جدید Stage شده نیز باید نمایش داده شوند.
        if (!results.contains(file.path)) {
            results.add(file.path);
        }
    }

    return true;
}


// --------------------------------------------------
// Check Staged File Content
// --------------------------------------------------

bool StagingService::isFileStagedWithCurrentContent(
    const std::string& relativePath
) const {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    StagingEntry entry;

    if (!repository.getStagingArea().getEntry(
        relativePath,
        entry
    )) {
        return false;
    }

    // اگر فایل برای حذف Stage شده باشد،
    // باید واقعاً در Workspace وجود نداشته باشد.
    if (entry.changeType == ChangeType::DELETED) {

        fs::path fullPath =
            fs::path(workspacePath) /
            fs::path(relativePath);

        return !FileManager::isFile(fullPath.string());
    }

    // بررسی هش محتوای فعلی فایل
    std::string currentHash;

    if (!workspaceService.getFileHash(
        relativePath,
        currentHash
    )) {
        return false;
    }

    return currentHash == entry.contentHash;
}



void StagingService::setWorkspacePath(const std::string& workspacePath) {
    this->workspacePath = workspacePath;
}
