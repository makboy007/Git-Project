#include "RemoteStorage.h"

#include <filesystem>
#include <cctype>
#include <fstream>
#include <iomanip>

using namespace std;
namespace fs = std::filesystem;
RemoteStorage::RemoteStorage() {}

// --------------------------------------------------
// Validation
// --------------------------------------------------

bool RemoteStorage::isValidPath(
    const string& path
) const {

    if (path.empty()) {
        return false;
    }

    return true;
}


bool RemoteStorage::isValidIdentifier(
    const string& value
) const {

    if (value.empty()) {
        return false;
    }

    for (char ch : value) {

        if (!isalnum(static_cast<unsigned char>(ch)) &&
            ch != '-' && ch != '_') {

            return false;
        }
    }

    return true;
}


// --------------------------------------------------
// Directory Check
// --------------------------------------------------

bool RemoteStorage::isDirectoryEmpty(
    const string& path
) const {

    if (!isValidPath(path)) {
        return false;
    }

    try {

        if (!fs::is_directory(path)) {
            return false;
        }

        return fs::directory_iterator(path) ==
            fs::directory_iterator();

    }
    catch (const fs::filesystem_error&) {

        return false;
    }
}


// --------------------------------------------------
// Repository Check
// --------------------------------------------------

bool RemoteStorage::isRepository(
    const string& path
) const {

    if (!isValidPath(path)) {
        return false;
    }

    fs::path repositoryPath =
        fs::path(path) / ".mygit";

    try {

        return
            fs::is_directory(repositoryPath) &&
            fs::is_regular_file(repositoryPath / "HEAD") &&
            fs::is_directory(repositoryPath / "commits") &&
            fs::is_directory(repositoryPath / "refs" / "heads");

    }
    catch (const fs::filesystem_error&) {

        return false;
    }
}


// --------------------------------------------------
// Copy Directory
// --------------------------------------------------

bool RemoteStorage::copyDirectory(
    const string& sourcePath,
    const string& destinationPath
) const {

    if (!isValidPath(sourcePath) ||
        !isValidPath(destinationPath)) {

        return false;
    }

    try {

        if (!fs::is_directory(sourcePath)) {
            return false;
        }

        if (fs::exists(destinationPath)) {
            return false;
        }

        fs::create_directories(destinationPath);

        for (const fs::directory_entry& entry :
            fs::directory_iterator(sourcePath)) {

            fs::path sourceItem = entry.path();

            fs::path destinationItem =
                fs::path(destinationPath) / sourceItem.filename();

            if (entry.is_directory()) {

                if (!copyDirectory(
                    sourceItem.string(),
                    destinationItem.string()
                )) {

                    return false;
                }
            }
            else if (entry.is_regular_file()) {

                fs::copy_file(
                    sourceItem,
                    destinationItem
                );
            }
        }

        return true;
    }
    catch (const fs::filesystem_error&) {

        return false;
    }
}


// --------------------------------------------------
// Copy Repository
// --------------------------------------------------

bool RemoteStorage::copyRepository(
    const string& sourcePath,
    const string& destinationPath
) const {

    if (!isRepository(sourcePath) ||
        !isValidPath(destinationPath)) {

        return false;
    }

    fs::path sourceRepository =
        fs::path(sourcePath) / ".mygit";

    fs::path destinationRepository =
        fs::path(destinationPath) / ".mygit";

    try {

        if (!fs::exists(destinationPath)) {
            fs::create_directories(destinationPath);
        }
        else if (!isDirectoryEmpty(destinationPath)) {
            return false;
        }

        return copyDirectory(
            sourceRepository.string(),
            destinationRepository.string()
        );
    }
    catch (const fs::filesystem_error&) {

        return false;
    }
}


// --------------------------------------------------
// Copy Commit
// --------------------------------------------------

bool RemoteStorage::copyCommit(
    const string& sourcePath,
    const string& destinationPath,
    const string& commitId
) const {

    if (!isRepository(sourcePath) ||
        !isRepository(destinationPath) ||
        !isValidIdentifier(commitId)) {

        return false;
    }

    fs::path sourceCommit =
        fs::path(sourcePath) /
        ".mygit" / "commits" / commitId;

    fs::path destinationCommit =
        fs::path(destinationPath) /
        ".mygit" / "commits" / commitId;

    try {

        if (!fs::is_directory(sourceCommit)) {
            return false;
        }

        if (fs::exists(destinationCommit)) {
            return false;
        }

        return copyDirectory(
            sourceCommit.string(),
            destinationCommit.string()
        );
    }
    catch (const fs::filesystem_error&) {

        return false;
    }
}


// --------------------------------------------------
// Copy Branch
// --------------------------------------------------

bool RemoteStorage::copyBranch(
    const string& sourcePath,
    const string& destinationPath,
    const string& branchName
) const {

    if (!isRepository(sourcePath) ||
        !isRepository(destinationPath) ||
        !isValidIdentifier(branchName)) {

        return false;
    }

    fs::path sourceBranch =
        fs::path(sourcePath) /
        ".mygit" / "refs" / "heads" / branchName;

    fs::path destinationBranch =
        fs::path(destinationPath) /
        ".mygit" / "refs" / "heads" / branchName;

    try {

        if (!fs::is_regular_file(sourceBranch)) {
            return false;
        }

        if (fs::exists(destinationBranch)) {
            return false;
        }

        fs::copy_file(
            sourceBranch,
            destinationBranch
        );

        return true;
    }
    catch (const fs::filesystem_error&) {

        return false;
    }
}

// --------------------------------------------------
// Prepare Empty Remote Repository
// --------------------------------------------------

bool RemoteStorage::prepareRemote(const string& path) const {
    if (!isValidPath(path)) return false;

    try {
        fs::path root(path);
        if (fs::exists(root)) {
            if (!fs::is_directory(root) || !isDirectoryEmpty(path))
                return isRepository(path);
        }
        else {
            fs::create_directories(root);
        }

        fs::path meta = root / ".mygit";
        fs::create_directories(meta / "commits");
        fs::create_directories(meta / "refs" / "heads");
        fs::create_directories(meta / "staging");
        fs::create_directories(meta / "pull-requests");

        ofstream head(meta / "HEAD");
        ofstream config(meta / "config");
        ofstream merge(meta / "MERGE_STATE");
        return head.good() && config.good() && merge.good();
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}

bool RemoteStorage::hasCommit(
    const string& repositoryPath, const string& commitId
) const {
    if (!isRepository(repositoryPath) || !isValidIdentifier(commitId))
        return false;
    return fs::is_directory(fs::path(repositoryPath) / ".mygit" / "commits" / commitId);
}

bool RemoteStorage::getBranchHead(
    const string& repositoryPath, const string& branchName,
    string& commitId
) const {
    commitId.clear();
    if (!isRepository(repositoryPath) || !isValidIdentifier(branchName))
        return false;

    try {
        ifstream input(fs::path(repositoryPath) / ".mygit" / "refs" / "heads" / branchName);
        if (!input) return false;
        string format;
        int version = 0;
        string parent, fork;
        input >> format >> version >> quoted(commitId) >> quoted(parent) >> quoted(fork);
        return input.good() || input.eof() ?
            (format == "MYGIT_BRANCH" && version == 1) : false;
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}

bool RemoteStorage::updateBranch(
    const string& sourcePath, const string& destinationPath,
    const string& branchName
) const {
    if (!isRepository(sourcePath) || !isRepository(destinationPath) ||
        !isValidIdentifier(branchName)) return false;

    fs::path source = fs::path(sourcePath) / ".mygit" / "refs" / "heads" / branchName;
    fs::path destination = fs::path(destinationPath) / ".mygit" / "refs" / "heads" / branchName;
    try {
        if (!fs::is_regular_file(source)) return false;
        fs::copy_file(source, destination, fs::copy_options::overwrite_existing);
        return true;
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}


bool RemoteStorage::hasBranch(
    const string& repositoryPath, const string& branchName
) const {
    if (!isRepository(repositoryPath) || !isValidIdentifier(branchName))
        return false;

    return fs::is_regular_file(fs::path(repositoryPath) / ".mygit" /
        "refs" / "heads" / branchName);
}

bool RemoteStorage::getBranchInfo(
    const string& repositoryPath, const string& branchName,
    string& parentBranchName, string& forkCommitId
) const {
    parentBranchName.clear();
    forkCommitId.clear();

    if (!isRepository(repositoryPath) || !isValidIdentifier(branchName))
        return false;

    try {
        ifstream input(fs::path(repositoryPath) / ".mygit" / "refs" /
            "heads" / branchName);
        if (!input) return false;

        string format;
        int version = 0;
        string headCommitId;
        if (!(input >> format >> version) || format != "MYGIT_BRANCH" || version != 1)
            return false;
        if (!(input >> quoted(headCommitId) >> quoted(parentBranchName) >> quoted(forkCommitId)))
            return false;
        return true;
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}

bool RemoteStorage::getCommitParentId(
    const string& repositoryPath, const string& commitId,
    string& parentCommitId
) const {
    parentCommitId.clear();
    if (!isRepository(repositoryPath) || !isValidIdentifier(commitId))
        return false;

    try {
        ifstream input(fs::path(repositoryPath) / ".mygit" / "commits" /
            commitId / "metadata");
        if (!input) return false;

        string format;
        int version = 0;
        string storedId, message, author, email, secondParent;
        long long timestamp = 0;
        int fileCount = 0;

        if (!(input >> format >> version) || format != "MYGIT_COMMIT" || version != 1)
            return false;
        if (!(input >> quoted(storedId) >> quoted(message) >> quoted(author) >>
            quoted(email) >> timestamp >> quoted(parentCommitId) >>
            quoted(secondParent) >> fileCount))
            return false;

        return storedId == commitId && fileCount >= 0;
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}


bool RemoteStorage::setBranchHead(
    const string& repositoryPath,
    const string& branchName,
    const string& newHead
) const {
    if (!isRepository(repositoryPath) ||
        !isValidIdentifier(branchName) ||
        !isValidIdentifier(newHead)) {
        return false;
    }

    fs::path branchPath =
        fs::path(repositoryPath) /
        ".mygit" / "refs" / "heads" / branchName;

    try {
        if (!fs::is_regular_file(branchPath)) {
            return false;
        }

        if (!hasCommit(repositoryPath, newHead)) {
            return false;
        }

        string parentBranch;
        string forkCommit;

        if (!getBranchInfo(
            repositoryPath,
            branchName,
            parentBranch,
            forkCommit)) {
            return false;
        }

        ofstream file(branchPath);

        if (!file.is_open()) {
            return false;
        }

        file << "MYGIT_BRANCH 1 "
            << quoted(newHead) << " "
            << quoted(parentBranch) << " "
            << quoted(forkCommit) << "\n";

        return file.good();
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}

