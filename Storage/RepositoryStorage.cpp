#include "RepositoryStorage.h"
#include "FileManager.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <limits>

using namespace std;
namespace fs = std::filesystem;


RepositoryStorage::RepositoryStorage(const string& projectPath) {
    repositoryPath =
        (fs::path(projectPath) / ".mygit").string();
}


// ساخت مسیر پوشه کامیت
string RepositoryStorage::getCommitDirectory(
    const string& commitId
) const {
    return (fs::path(repositoryPath) / "commits" / commitId).string();
}


// بررسی معتبر بودن شناسه
bool RepositoryStorage::isValidIdentifier(
    const string& id
) const {
    if (id.empty()) {
        return false;
    }

    for (char ch : id) {
        if (!isalnum(static_cast<unsigned char>(ch)) &&
            ch != '-' && ch != '_') {
            return false;
        }
    }

    return true;
}


// ایجاد ساختار اولیه مخزن
bool RepositoryStorage::initialize(
    const string& initialBranchName
) {
    if (!isValidIdentifier(initialBranchName)) {
        return false;
    }

    // اگر مخزن از قبل وجود داشته باشد، دوباره ساخته نمی‌شود.
    if (FileManager::exists(repositoryPath)) {
        return false;
    }

    // ایجاد پوشه اصلی
    if (!FileManager::createDirectories(repositoryPath)) {
        return false;
    }

    // ایجاد پوشه‌های داخلی
    bool directoriesCreated =
        FileManager::createDirectories(
            repositoryPath + "/staging"
        ) &&
        FileManager::createDirectories(
            repositoryPath + "/refs/heads"
        ) &&
        FileManager::createDirectories(
            repositoryPath + "/commits"
        ) &&
        FileManager::createDirectories(
            repositoryPath + "/pull-requests"
        );

    if (!directoriesCreated) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    // تنظیم شاخه فعلی
    string headContent =
        "ref: refs/heads/" + initialBranchName;

    if (!FileManager::writeFile(
        repositoryPath + "/HEAD",
        headContent
    )) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    // ایجاد فایل تنظیمات
    if (!FileManager::writeFile(
        repositoryPath + "/config",
        ""
    )) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    // ایجاد فایل وضعیت ادغام
    if (!FileManager::writeFile(
        repositoryPath + "/MERGE_STATE",
        ""
    )) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    // ایجاد مرجع شاخه اولیه
    if (!FileManager::writeFile(
        repositoryPath + "/refs/heads/" + initialBranchName,
        ""
    )) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    return true;
}


// بررسی وجود مخزن
bool RepositoryStorage::isInitialized() const {
    return FileManager::isDirectory(repositoryPath) &&
        FileManager::isFile(repositoryPath + "/HEAD") &&
        FileManager::isDirectory(repositoryPath + "/commits") &&
        FileManager::isDirectory(repositoryPath + "/refs/heads");
}


// ذخیره اطلاعات کامیت
bool RepositoryStorage::saveCommit(
    const Commit& commit
) const {
    const string& commitId = commit.getId();

    if (!isInitialized() ||
        !isValidIdentifier(commitId)) {
        return false;
    }

    string commitDirectory =
        getCommitDirectory(commitId);

    // اگر کامیت قبلاً ذخیره شده باشد، عملیات انجام نمی‌شود.
    if (FileManager::exists(commitDirectory)) {
        return false;
    }

    // ایجاد پوشه کامیت و پوشه files
    if (!FileManager::createDirectories(
        commitDirectory + "/files"
    )) {
        return false;
    }

    // آماده‌سازی اطلاعات برای ذخیره
    ostringstream data;

    data << "MYGIT_COMMIT 1\n";

    data << quoted(commit.getId()) << '\n';
    data << quoted(commit.getMessage()) << '\n';
    data << quoted(commit.getAuthorName()) << '\n';
    data << quoted(commit.getAuthorEmail()) << '\n';

    data << static_cast<long long>(
        commit.getTimestamp()
        ) << '\n';

    data << quoted(commit.getParentCommitId()) << '\n';
    data << quoted(commit.getSecondParentCommitId()) << '\n';

    int fileCount = commit.getFileCount();

    data << fileCount << '\n';

    // دریافت اطلاعات فایل‌های کامیت از AVLTree
    if (fileCount > 0) {
        string* paths = new string[fileCount];
        TrackedFile* trackedFiles = new TrackedFile[fileCount];

        commit.getFiles().copyInOrder(
            paths,
            trackedFiles
        );

        for (int i = 0; i < fileCount; i++) {
            data << quoted(trackedFiles[i].getPath()) << '\n';
            data << quoted(trackedFiles[i].getContentHash()) << '\n';
            data << quoted(trackedFiles[i].getSourceCommitId()) << '\n';
        }

        delete[] paths;
        delete[] trackedFiles;
    }

    // ذخیره اطلاعات در metadata
    if (!FileManager::writeFile(
        commitDirectory + "/metadata",
        data.str()
    )) {
        FileManager::removeDirectory(commitDirectory);
        return false;
    }

    return true;
}


// بازیابی اطلاعات کامیت
bool RepositoryStorage::loadCommit(
    const string& commitId,
    Commit*& output
) const {
    output = nullptr;

    if (!isInitialized() ||
        !isValidIdentifier(commitId)) {
        return false;
    }

    string metadataPath =
        getCommitDirectory(commitId) + "/metadata";

    string content;

    if (!FileManager::readFile(metadataPath, content)) {
        return false;
    }

    istringstream data(content);

    string format;
    int version;

    data >> format >> version;

    if (!data ||
        format != "MYGIT_COMMIT" ||
        version != 1) {
        return false;
    }

    string id;
    string message;
    string authorName;
    string authorEmail;

    string parentCommitId;
    string secondParentCommitId;

    long long timestamp;
    int fileCount;

    data >> quoted(id);
    data >> quoted(message);
    data >> quoted(authorName);
    data >> quoted(authorEmail);
    data >> timestamp;
    data >> quoted(parentCommitId);
    data >> quoted(secondParentCommitId);
    data >> fileCount;

    if (!data ||
        id != commitId ||
        fileCount < 0 ||
        fileCount > 1000000) {
        return false;
    }

    if (timestamp < numeric_limits<time_t>::min() ||
        timestamp > numeric_limits<time_t>::max()) {
        return false;
    }

    Commit* loadedCommit = new Commit(
        id,
        message,
        authorName,
        authorEmail,
        parentCommitId,
        secondParentCommitId,
        static_cast<time_t>(timestamp)
    );

    // بازیابی فایل‌های کامیت
    for (int i = 0; i < fileCount; i++) {
        string path;
        string contentHash;
        string sourceCommitId;

        data >> quoted(path);
        data >> quoted(contentHash);
        data >> quoted(sourceCommitId);

        if (!data ||
            path.empty() ||
            !loadedCommit->addFile(
                TrackedFile(
                    path,
                    contentHash,
                    sourceCommitId
                )
            )) {

            delete loadedCommit;
            return false;
        }
    }

    output = loadedCommit;

    return true;
}


// بررسی وجود کامیت
bool RepositoryStorage::commitExists(
    const string& commitId
) const {
    if (!isValidIdentifier(commitId)) {
        return false;
    }

    string metadataPath =
        getCommitDirectory(commitId) + "/metadata";

    return FileManager::isFile(metadataPath);
}


// به‌روزرسانی HEAD یک شاخه
bool RepositoryStorage::updateBranchHead(
    const string& branchName,
    const string& commitId
) const {
    if (!isInitialized() ||
        !isValidIdentifier(branchName)) {
        return false;
    }

    if (!commitId.empty() &&
        !isValidIdentifier(commitId)) {
        return false;
    }

    string branchPath =
        repositoryPath + "/refs/heads/" + branchName;

    if (!FileManager::isFile(branchPath)) {
        return false;
    }

    return FileManager::writeFile(
        branchPath,
        commitId
    );
}