
#include "FileManager.h"

#include <fstream>
#include <filesystem>
#include "../Exceptions/VcsException.h"

using namespace std;
namespace fs = std::filesystem;

bool FileManager::exists(const string& path) {
    try { return fs::exists(path); }
    catch (const fs::filesystem_error& error) { throw StorageException(error.what()); }
}

bool FileManager::isFile(const string& path) {
    try { return fs::is_regular_file(path); }
    catch (const fs::filesystem_error& error) { throw StorageException(error.what()); }
}

bool FileManager::isDirectory(const string& path) {
    try { return fs::is_directory(path); }
    catch (const fs::filesystem_error& error) { throw StorageException(error.what()); }
}

bool FileManager::createDirectory(const string& path) {
    if (path.empty()) {
        return false;
    }

    try {
        if (fs::exists(path)) return fs::is_directory(path);
        return fs::create_directory(path);
    }
    catch (const fs::filesystem_error& error) { throw StorageException(error.what()); }
}

bool FileManager::createDirectories(const string& path) {
    if (path.empty()) {
        return false;
    }

    try {
        if (fs::exists(path)) return fs::is_directory(path);
        return fs::create_directories(path);
    }
    catch (const fs::filesystem_error& error) { throw StorageException(error.what()); }
}

bool FileManager::readFile(
    const string& path,
    string& content
) {
    if (!isFile(path)) {
        return false;
    }

    ifstream file(path, ios::binary);

    if (!file.is_open()) {
        return false;
    }

    content.clear();

    char ch;
    while (file.get(ch)) {
        content += ch;
    }

    return !file.bad();
}

bool FileManager::writeFile(
    const string& path,
    const string& content
) {
    ofstream file(path, ios::binary | ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    file.write(content.c_str(), content.size());

    return file.good();
}

bool FileManager::copyFile(
    const string& sourcePath,
    const string& destinationPath
) {
    if (!isFile(sourcePath) || destinationPath.empty()) {
        return false;
    }

    try {
        fs::copy_file(
            sourcePath,
            destinationPath,
            fs::copy_options::overwrite_existing
        );

        return true;
    }
    catch (const fs::filesystem_error& error) {
        throw StorageException(error.what());
    }
}

bool FileManager::removeFile(const string& path) {
    if (!isFile(path)) {
        return false;
    }

    try { return fs::remove(path); }
    catch (const fs::filesystem_error& error) { throw StorageException(error.what()); }
}

bool FileManager::removeDirectory(const string& path) {
    if (!isDirectory(path)) {
        return false;
    }

    try {
        fs::remove_all(path);
        return !fs::exists(path);
    }
    catch (const fs::filesystem_error& error) { throw StorageException(error.what()); }
}
