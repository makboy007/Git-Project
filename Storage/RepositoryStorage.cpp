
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


// --------------------------------------------------
// Constructor
// --------------------------------------------------

RepositoryStorage::RepositoryStorage(const string& projectPath) {
    repositoryPath =
        (fs::path(projectPath) / ".mygit").string();
}

void RepositoryStorage::setProjectPath(const string& projectPath) {
    repositoryPath = (fs::path(projectPath) / ".mygit").string();
}


// --------------------------------------------------
// Path Helpers
// --------------------------------------------------

string RepositoryStorage::getCommitDirectory(
    const string& commitId
) const {
    return (fs::path(repositoryPath) / "commits" / commitId).string();
}

string RepositoryStorage::getBranchPath(
    const string& branchName
) const {
    return (fs::path(repositoryPath) / "refs" / "heads" / branchName).string();
}


// --------------------------------------------------
// Validation
// --------------------------------------------------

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


bool RepositoryStorage::isValidRelativeFilePath(const string& path) const {
    if (path.empty()) return false;

    fs::path filePath(path);
    if (filePath.is_absolute() || filePath.has_root_name() ||
        filePath.has_root_directory()) return false;

    for (const fs::path& part : filePath) {
        if (part.empty() || part == "." || part == "..") return false;
    }

    // The repository's private directory must never be addressable as a file.
    if (*filePath.begin() == ".mygit") return false;
    return true;
}


// --------------------------------------------------
// Initialize Repository
// --------------------------------------------------

bool RepositoryStorage::initialize(
    const string& initialBranchName
) {
    if (!isValidIdentifier(initialBranchName)) {
        return false;
    }

    if (FileManager::exists(repositoryPath)) {
        return false;
    }

    if (!FileManager::createDirectories(repositoryPath)) {
        return false;
    }

    bool directoriesCreated =
        FileManager::createDirectories(repositoryPath + "/staging") &&
        FileManager::createDirectories(repositoryPath + "/refs/heads") &&
        FileManager::createDirectories(repositoryPath + "/commits") &&
        FileManager::createDirectories(repositoryPath + "/pull-requests");

    if (!directoriesCreated) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    string headContent =
        "ref: refs/heads/" + initialBranchName;

    if (!FileManager::writeFile(
        repositoryPath + "/HEAD",
        headContent
    )) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    if (!FileManager::writeFile(
        repositoryPath + "/config", ""
    )) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    if (!FileManager::writeFile(
        repositoryPath + "/MERGE_STATE", ""
    )) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    // شاخه اولیه، شاخه ریشه است.
    if (!saveBranch(initialBranchName, "", "", "")) {
        FileManager::removeDirectory(repositoryPath);
        return false;
    }

    return true;
}


// --------------------------------------------------
// Repository Status
// --------------------------------------------------

bool RepositoryStorage::isInitialized() const {
    return FileManager::isDirectory(repositoryPath) &&
        FileManager::isFile(repositoryPath + "/HEAD") &&
        FileManager::isDirectory(repositoryPath + "/commits") &&
        FileManager::isDirectory(repositoryPath + "/refs/heads");
}


// --------------------------------------------------
// Load Current Branch
// --------------------------------------------------

bool RepositoryStorage::loadCurrentBranch(
    string& branchName
) const {
    branchName.clear();

    if (!isInitialized()) {
        return false;
    }

    string content;

    if (!FileManager::readFile(
        repositoryPath + "/HEAD",
        content
    )) {
        return false;
    }

    const string prefix = "ref: refs/heads/";

    if (content.compare(0, prefix.size(), prefix) != 0) {
        // حالت Detached HEAD فعلاً در این متد پشتیبانی نمی‌شود.
        return false;
    }

    string name = content.substr(prefix.size());

    if (!isValidIdentifier(name)) {
        return false;
    }

    if (!FileManager::isFile(getBranchPath(name))) {
        return false;
    }

    branchName = name;
    return true;
}


bool RepositoryStorage::saveCurrentBranch(const string& branchName) const {
    if (!isInitialized() || !isValidIdentifier(branchName) ||
        !FileManager::isFile(getBranchPath(branchName))) return false;
    return FileManager::writeFile(repositoryPath + "/HEAD",
        "ref: refs/heads/" + branchName);
}

bool RepositoryStorage::loadHead(string& value, bool& detached) const {
    value.clear();
    detached = false;

    if (!isInitialized()) return false;

    string content;
    if (!FileManager::readFile(repositoryPath + "/HEAD", content)) return false;

    const string prefix = "ref: refs/heads/";
    if (content.compare(0, prefix.size(), prefix) == 0) {
        value = content.substr(prefix.size());
        if (!isValidIdentifier(value) ||
            !FileManager::isFile(getBranchPath(value))) return false;
        return true;
    }

    if (!isValidIdentifier(content) ||
        !FileManager::isFile(getCommitDirectory(content) + "/metadata")) return false;

    value = content;
    detached = true;
    return true;
}

bool RepositoryStorage::saveDetachedHead(const string& commitId) const {
    if (!isInitialized() || !isValidIdentifier(commitId) ||
        !FileManager::isFile(getCommitDirectory(commitId) + "/metadata")) return false;

    return FileManager::writeFile(repositoryPath + "/HEAD", commitId);
}


bool RepositoryStorage::hasActiveMerge() const {

    if (!isInitialized()) {
        return false;
    }

    string mergePath = repositoryPath + "/MERGE_STATE";

    // نبودن فایل به معنی نبودن Merge فعال است.
    if (!FileManager::isFile(mergePath)) {
        return false;
    }

    // اگر فایل وجود دارد ولی قابل خواندن نیست،
    // نباید اجازه شروع Merge جدید بدهیم.
    string content;

    if (!FileManager::readFile(mergePath, content)) {
        return true;
    }

    return !content.empty();
}



// --------------------------------------------------
// Save Commit
// --------------------------------------------------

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

    if (FileManager::isFile(commitDirectory + "/metadata")) {
        return false;
    }

    if (!FileManager::createDirectories(commitDirectory + "/files")) {
        return false;
    }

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

    if (!FileManager::writeFile(
        commitDirectory + "/metadata",
        data.str()
    )) {
        FileManager::removeDirectory(commitDirectory);
        return false;
    }

    return true;
}


// --------------------------------------------------
// Physical file contents
// --------------------------------------------------

bool RepositoryStorage::saveFileContent(
    const string& commitId,
    const string& relativePath,
    const string& content
) const {
    if (!isInitialized() || !isValidIdentifier(commitId) ||
        !isValidRelativeFilePath(relativePath) || commitExists(commitId)) {
        return false;
    }

    fs::path destination = fs::path(getCommitDirectory(commitId)) /
        "files" / fs::path(relativePath);

    try {
        fs::path base = fs::absolute(
            fs::path(getCommitDirectory(commitId)) / "files").lexically_normal();
        fs::path normalized = fs::absolute(destination).lexically_normal();
        fs::path relative = normalized.lexically_relative(base);
        if (relative.empty() || relative.is_absolute()) return false;
        for (const fs::path& part : relative) if (part == "..") return false;

        if (!FileManager::createDirectories(destination.parent_path().string()))
            return false;
        return FileManager::writeFile(destination.string(), content);
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}

bool RepositoryStorage::loadFileContent(
    const string& commitId,
    const string& relativePath,
    string& content
) const {
    content.clear();
    if (!isInitialized() || !isValidIdentifier(commitId) ||
        !isValidRelativeFilePath(relativePath) || !commitExists(commitId)) {
        return false;
    }

    fs::path source = fs::path(getCommitDirectory(commitId)) /
        "files" / fs::path(relativePath);
    try {
        fs::path base = fs::absolute(
            fs::path(getCommitDirectory(commitId)) / "files").lexically_normal();
        fs::path normalized = fs::absolute(source).lexically_normal();
        fs::path relative = normalized.lexically_relative(base);
        if (relative.empty() || relative.is_absolute()) return false;
        for (const fs::path& part : relative) if (part == "..") return false;
        return FileManager::readFile(source.string(), content);
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}

bool RepositoryStorage::removeCommitData(const string& commitId) const {
    if (!isInitialized() || !isValidIdentifier(commitId)) return false;
    string directory = getCommitDirectory(commitId);
    if (!FileManager::isDirectory(directory)) return true;
    return FileManager::removeDirectory(directory);
}


// --------------------------------------------------
// Load Commit
// --------------------------------------------------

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
                TrackedFile(path, contentHash, sourceCommitId)
            )) {

            delete loadedCommit;
            return false;
        }
    }

    output = loadedCommit;
    return true;
}


// --------------------------------------------------
// Commit Exists
// --------------------------------------------------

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


// --------------------------------------------------
// Save Branch
// --------------------------------------------------

bool RepositoryStorage::saveBranch(
    const string& branchName,
    const string& headCommitId,
    const string& parentBranchName,
    const string& forkCommitId
) const {
    if (!isInitialized() ||
        !isValidIdentifier(branchName)) {
        return false;
    }

    if (!headCommitId.empty() &&
        !isValidIdentifier(headCommitId)) {
        return false;
    }

    // شاخه ریشه والد و نقطه انشعاب ندارد.
    if (parentBranchName.empty() != forkCommitId.empty()) {
        return false;
    }

    if (!parentBranchName.empty() &&
        !isValidIdentifier(parentBranchName)) {
        return false;
    }

    if (!forkCommitId.empty() &&
        !isValidIdentifier(forkCommitId)) {
        return false;
    }

    ostringstream data;

    data << "MYGIT_BRANCH 1\n";
    data << quoted(headCommitId) << '\n';
    data << quoted(parentBranchName) << '\n';
    data << quoted(forkCommitId) << '\n';

    return FileManager::writeFile(
        getBranchPath(branchName),
        data.str()
    );
}


// --------------------------------------------------
// Load Branch
// --------------------------------------------------

bool RepositoryStorage::loadBranch(
    const string& branchName,
    string& headCommitId,
    string& parentBranchName,
    string& forkCommitId
) const {
    headCommitId.clear();
    parentBranchName.clear();
    forkCommitId.clear();

    if (!isInitialized() ||
        !isValidIdentifier(branchName)) {
        return false;
    }

    string content;

    if (!FileManager::readFile(
        getBranchPath(branchName),
        content
    )) {
        return false;
    }

    istringstream data(content);

    string format;
    int version;

    data >> format >> version;

    if (!data ||
        format != "MYGIT_BRANCH" ||
        version != 1) {
        return false;
    }

    data >> quoted(headCommitId);
    data >> quoted(parentBranchName);
    data >> quoted(forkCommitId);

    if (!data) {
        return false;
    }

    if ((!headCommitId.empty() &&
        !isValidIdentifier(headCommitId)) ||
        (!parentBranchName.empty() &&
            !isValidIdentifier(parentBranchName)) ||
        (!forkCommitId.empty() &&
            !isValidIdentifier(forkCommitId))) {
        return false;
    }

    if (parentBranchName.empty() != forkCommitId.empty()) {
        return false;
    }

    return true;
}


// --------------------------------------------------
// Branch Count
// --------------------------------------------------

int RepositoryStorage::getBranchCount() const {
    if (!isInitialized()) {
        return -1;
    }

    int count = 0;

    try {
        fs::path headsPath =
            fs::path(repositoryPath) / "refs" / "heads";

        for (const auto& entry : fs::directory_iterator(headsPath)) {
            if (entry.is_regular_file() &&
                isValidIdentifier(entry.path().filename().string())) {
                count++;
            }
        }
    }
    catch (const fs::filesystem_error&) {
        return -1;
    }

    return count;
}


// --------------------------------------------------
// Get Branch Names
// --------------------------------------------------

bool RepositoryStorage::getBranchNames(
    string* output,
    int outputCapacity
) const {
    if (!isInitialized() || output == nullptr) {
        return false;
    }

    int count = getBranchCount();

    if (count < 0 || outputCapacity < count) {
        return false;
    }

    int index = 0;

    try {
        fs::path headsPath =
            fs::path(repositoryPath) / "refs" / "heads";

        for (const auto& entry : fs::directory_iterator(headsPath)) {
            if (entry.is_regular_file()) {
                string name = entry.path().filename().string();

                if (isValidIdentifier(name)) {
                    output[index++] = name;
                }
            }
        }
    }
    catch (const fs::filesystem_error&) {
        return false;
    }

    return index == count;
}


// --------------------------------------------------
// Commit Count
// --------------------------------------------------

int RepositoryStorage::getCommitCount() const {
    if (!isInitialized()) {
        return -1;
    }

    int count = 0;

    try {
        fs::path commitsPath =
            fs::path(repositoryPath) / "commits";

        for (const auto& entry : fs::directory_iterator(commitsPath)) {
            if (entry.is_directory()) {
                string id = entry.path().filename().string();

                if (isValidIdentifier(id) &&
                    FileManager::isFile(
                        (entry.path() / "metadata").string()
                    )) {
                    count++;
                }
            }
        }
    }
    catch (const fs::filesystem_error&) {
        return -1;
    }

    return count;
}


// --------------------------------------------------
// Get Commit IDs
// --------------------------------------------------

bool RepositoryStorage::getCommitIds(
    string* output,
    int outputCapacity
) const {
    if (!isInitialized() || output == nullptr) {
        return false;
    }

    int count = getCommitCount();

    if (count < 0 || outputCapacity < count) {
        return false;
    }

    int index = 0;

    try {
        fs::path commitsPath =
            fs::path(repositoryPath) / "commits";

        for (const auto& entry : fs::directory_iterator(commitsPath)) {
            if (entry.is_directory()) {
                string id = entry.path().filename().string();

                if (isValidIdentifier(id) &&
                    FileManager::isFile(
                        (entry.path() / "metadata").string()
                    )) {
                    output[index++] = id;
                }
            }
        }
    }
    catch (const fs::filesystem_error&) {
        return false;
    }

    return index == count;
}


// --------------------------------------------------
// Update Branch HEAD
// --------------------------------------------------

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

    string oldHead;
    string parentBranch;
    string forkCommit;

    if (!loadBranch(
        branchName,
        oldHead,
        parentBranch,
        forkCommit
    )) {
        return false;
    }

    // اطلاعات والد و نقطه انشعاب حفظ می‌شوند.
    return saveBranch(
        branchName,
        commitId,
        parentBranch,
        forkCommit
    );
}


// --------------------------------------------------
// Save Merge State
// --------------------------------------------------

bool RepositoryStorage::saveMergeState(
    const string& content
) const {

    if (!isInitialized() || content.empty()) {
        return false;
    }

    return FileManager::writeFile(
        repositoryPath + "/MERGE_STATE",
        content
    );
}


// --------------------------------------------------
// Load Merge State
// --------------------------------------------------

bool RepositoryStorage::loadMergeState(
    string& content
) const {

    content.clear();

    if (!isInitialized()) {
        return false;
    }

    string path = repositoryPath + "/MERGE_STATE";

    if (!FileManager::isFile(path)) {
        return false;
    }

    return FileManager::readFile(path, content);
}


// --------------------------------------------------
// Clear Merge State
// --------------------------------------------------

bool RepositoryStorage::clearMergeState() const {

    if (!isInitialized()) {
        return false;
    }

    string path = repositoryPath + "/MERGE_STATE";

    // اگر فایل از قبل وجود نداشته باشد،
    // وضعیت پاک محسوب می‌شود.
    if (!FileManager::exists(path)) {
        return true;
    }

    if (!FileManager::isFile(path)) {
        return false;
    }

    return FileManager::removeFile(path);
}



// --------------------------------------------------
// Save Staging Data
// --------------------------------------------------

bool RepositoryStorage::saveStagingData(const string& content) const {
    if (!isInitialized()) return false;

    const string stagingDirectory = repositoryPath + "/staging";
    if (!FileManager::createDirectories(stagingDirectory)) return false;

    return FileManager::writeFile(stagingDirectory + "/index", content);
}

// --------------------------------------------------
// Load Staging Data
// --------------------------------------------------

bool RepositoryStorage::loadStagingData(string& content) const {
    content.clear();
    if (!isInitialized()) return false;

    const string indexPath = repositoryPath + "/staging/index";

    // نبودن فایل index به معنی Staging خالی است.
    if (!FileManager::exists(indexPath)) return true;
    if (!FileManager::isFile(indexPath)) return false;

    return FileManager::readFile(indexPath, content);
}
