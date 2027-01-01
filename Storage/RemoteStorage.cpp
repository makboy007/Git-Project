#include "RemoteStorage.h"

#include <filesystem>
#include <cctype>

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