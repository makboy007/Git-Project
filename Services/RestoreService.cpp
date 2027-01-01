
#include "RestoreService.h"

#include "../Storage/FileManager.h"
#include "../Algorithms/Hasher.h"

#include <filesystem>

namespace fs = std::filesystem;

RestoreService::RestoreService(
    Repository& repository,
    IRepositoryDataSource& dataSource,
    StagingService& stagingService,
    const std::string& workspacePath
)
    : repository(repository),
    dataSource(dataSource),
    stagingService(stagingService),
    workspacePath(workspacePath) {
}


// --------------------------------------------------
// Validate relative path
// --------------------------------------------------

bool RestoreService::isValidRelativePath(
    const std::string& relativePath
) const {

    if (relativePath.empty()) {
        return false;
    }

    fs::path filePath(relativePath);

    if (filePath.is_absolute() ||
        filePath.has_root_name() ||
        filePath.has_root_directory()) {
        return false;
    }

    for (const fs::path& part : filePath) {

        if (part.empty() ||
            part == "." ||
            part == "..") {
            return false;
        }
    }

    // مخزن نباید توسط Restore قابل دسترسی باشد.
    if (*filePath.begin() == ".mygit") {
        return false;
    }

    return true;
}


// --------------------------------------------------
// Get physical file content
// --------------------------------------------------

bool RestoreService::getFileContent(
    const std::string& commitId,
    const TrackedFile& trackedFile,
    std::string& content
) const {

    content.clear();

    if (commitId.empty()) {
        return false;
    }

    // فایل‌های بدون تغییر ممکن است نسخه فیزیکی
    // خود را در یک Commit قدیمی‌تر داشته باشند.
    std::string physicalCommitId =
        trackedFile.getSourceCommitId();

    if (physicalCommitId.empty()) {
        physicalCommitId = commitId;
    }

    if (!dataSource.loadFileContent(
        physicalCommitId,
        trackedFile.getPath(),
        content
    )) {
        return false;
    }

    // بررسی صحت محتوای بازیابی‌شده
    if (Hasher::hashBlob(content) !=
        trackedFile.getContentHash()) {
        content.clear();
        return false;
    }

    return true;
}


// --------------------------------------------------
// Restore from current Commit
// --------------------------------------------------

bool RestoreService::restoreFromCommit(
    const std::string& relativePath
) const {

    Commit* currentCommit =
        repository.getCurrentCommit();

    // در مخزن بدون Commit نسخه‌ای برای بازیابی نداریم.
    if (currentCommit == nullptr) {
        return false;
    }

    TrackedFile trackedFile;

    if (!currentCommit->getFile(
        relativePath,
        trackedFile
    )) {
        return false;
    }

    std::string content;

    if (!getFileContent(
        currentCommit->getId(),
        trackedFile,
        content
    )) {
        return false;
    }

    fs::path destination =
        fs::path(workspacePath) / fs::path(relativePath);

    try {

        // ایجاد پوشه‌های موردنیاز
        fs::path parentDirectory =
            destination.parent_path();

        if (!parentDirectory.empty() &&
            !FileManager::createDirectories(
                parentDirectory.string()
            )) {
            return false;
        }

        return FileManager::writeFile(
            destination.string(),
            content
        );
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}


// --------------------------------------------------
// Restore from Staging
// --------------------------------------------------

bool RestoreService::restoreFromStaging(
    const std::string& relativePath,
    const StagingEntry& entry
) const {

    fs::path destination =
        fs::path(workspacePath) / fs::path(relativePath);

    // اگر حذف فایل Stage شده باشد،
    // وضعیت Stage شده یعنی فایل وجود نداشته باشد.
    if (entry.changeType == ChangeType::DELETED) {

        if (!FileManager::exists(destination.string())) {
            return true;
        }

        if (!FileManager::isFile(destination.string())) {
            return false;
        }

        return FileManager::removeFile(
            destination.string()
        );
    }

    // برای فایل‌های ADDED و MODIFIED،
    // محتوای فعلی باید با هش ثبت‌شده در Staging
    // مطابقت داشته باشد.
    //
    // در این پروژه محتوای مستقل Staging ذخیره نمی‌شود.
    // بنابراین اگر فایل بعد از Stage شدن تغییر کرده باشد،
    // امکان بازیابی نسخه قبلی وجود ندارد.

    std::string content;

    if (!FileManager::readFile(
        destination.string(),
        content
    )) {
        return false;
    }

    if (Hasher::hashBlob(content) != entry.contentHash) {
        return false;
    }

    // محتوای Working Area همان نسخه Stage شده است.
    // نیازی به بازنویسی فایل نیست.
    return true;
}


// --------------------------------------------------
// Restore file in Working Area
// --------------------------------------------------

bool RestoreService::restoreFile(
    const std::string& relativePath
) const {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    StagingEntry entry;

    // ابتدا وضعیت فایل در Staging بررسی می‌شود.
    if (repository.getStagingArea().getEntry(
        relativePath,
        entry
    )) {

        return restoreFromStaging(
            relativePath,
            entry
        );
    }

    // اگر فایل Stage نشده باشد،
    // نسخه آخرین Commit بازیابی می‌شود.
    return restoreFromCommit(relativePath);
}


// --------------------------------------------------
// Restore staged file
// --------------------------------------------------

bool RestoreService::restoreStagedFile(
    const std::string& relativePath
) {

    if (!isValidRelativePath(relativePath)) {
        return false;
    }

    // تنها ورودی Staging حذف می‌شود.
    // محتوای Working Area دست‌نخورده باقی می‌ماند.
    if (!repository.getStagingArea().hasEntry(
        relativePath
    )) {
        return false;
    }

    return stagingService.removeFile(
        relativePath
    );
}


// --------------------------------------------------
// Restore complete snapshot for checkout
// --------------------------------------------------

bool RestoreService::checkoutCommitFiles(Commit* targetCommit) const {
    if (targetCommit == nullptr) return false;

    Commit* currentCommit = repository.getCurrentCommit();
    if (currentCommit == nullptr) return false;

    fs::path rootPath = fs::absolute(workspacePath).lexically_normal();

    // ابتدا فایل‌های نسخه فعلی حذف می‌شوند.
    int oldCount = currentCommit->getFileCount();
    if (oldCount > 0) {
        std::string* oldPaths = new std::string[oldCount];
        TrackedFile* oldFiles = new TrackedFile[oldCount];
        currentCommit->getFiles().copyInOrder(oldPaths, oldFiles);

        for (int i = 0; i < oldCount; i++) {
            if (!isValidRelativePath(oldPaths[i])) {
                delete[] oldPaths;
                delete[] oldFiles;
                return false;
            }

            fs::path fullPath = (rootPath / fs::path(oldPaths[i])).lexically_normal();
            if (fs::exists(fullPath)) {
                if (!fs::is_regular_file(fullPath) || !fs::remove(fullPath)) {
                    delete[] oldPaths;
                    delete[] oldFiles;
                    return false;
                }
            }

            // پوشه‌های خالی مسیر فایل حذف می‌شوند.
            fs::path parent = fullPath.parent_path();
            while (parent != rootPath && parent.string().size() >= rootPath.string().size()) {
                std::error_code error;
                bool removed = fs::remove(parent, error);
                if (error || !removed) break;
                parent = parent.parent_path();
            }
        }

        delete[] oldPaths;
        delete[] oldFiles;
    }

    // سپس تمام فایل‌های کامیت مقصد بازیابی می‌شوند.
    int newCount = targetCommit->getFileCount();
    if (newCount == 0) return true;

    std::string* newPaths = new std::string[newCount];
    TrackedFile* newFiles = new TrackedFile[newCount];
    targetCommit->getFiles().copyInOrder(newPaths, newFiles);

    for (int i = 0; i < newCount; i++) {
        if (!isValidRelativePath(newPaths[i])) {
            delete[] newPaths;
            delete[] newFiles;
            return false;
        }

        std::string content;
        if (!getFileContent(targetCommit->getId(), newFiles[i], content)) {
            delete[] newPaths;
            delete[] newFiles;
            return false;
        }

        fs::path destination = (rootPath / fs::path(newPaths[i])).lexically_normal();
        fs::path parent = destination.parent_path();
        if (!parent.empty() && !FileManager::createDirectories(parent.string())) {
            delete[] newPaths;
            delete[] newFiles;
            return false;
        }

        if (!FileManager::writeFile(destination.string(), content)) {
            delete[] newPaths;
            delete[] newFiles;
            return false;
        }
    }

    delete[] newPaths;
    delete[] newFiles;
    return true;
}




void RestoreService::setWorkspacePath(const std::string& workspacePath) {
    this->workspacePath = workspacePath;
}
