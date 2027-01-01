
#include "ConfigStorage.h"

#include "FileManager.h"

#include <sstream>
#include <filesystem>

namespace fs = std::filesystem;

ConfigStorage::ConfigStorage(const string& projectPath) {
    configPath = projectPath + "/.mygit/config";
}

void ConfigStorage::setProjectPath(const string& projectPath) {
    configPath = (fs::path(projectPath) / ".mygit" / "config").string();
}

bool ConfigStorage::saveConfig(const Config& config) const {

    string content;

    content += "authorName=" + config.getAuthorName() + "\n";
    content += "authorEmail=" + config.getAuthorEmail() + "\n";
    content += "remotePath=" + config.getRemotePath() + "\n";

    return FileManager::writeFile(configPath, content);
}

bool ConfigStorage::loadConfig(Config& config) const {

    string content;

    if (!FileManager::readFile(configPath, content)) {
        return false;
    }

    string authorName;
    string authorEmail;
    string remotePath;

    bool hasName = false;
    bool hasEmail = false;
    bool hasRemotePath = false;

    istringstream input(content);
    string line;

    while (getline(input, line)) {

        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        size_t separator = line.find('=');

        if (separator == string::npos) {
            continue;
        }

        string key = line.substr(0, separator);
        string value = line.substr(separator + 1);

        if (key == "authorName") {
            authorName = value;
            hasName = true;
        }
        else if (key == "authorEmail") {
            authorEmail = value;
            hasEmail = true;
        }
        else if (key == "remotePath") {
            remotePath = value;
            hasRemotePath = true;
        }
    }

    // بررسی معتبر بودن اطلاعات نویسنده
    if (hasName != hasEmail) {
        return false;
    }

    if (hasName &&
        (!authorName.empty() || !authorEmail.empty())) {

        if (authorName.empty() ||
            authorEmail.find('@') == string::npos) {
            return false;
        }
    }

    // بررسی معتبر بودن مسیر ریموت
    if (hasRemotePath && remotePath.empty()) {
        return false;
    }

    // ساخت تنظیمات بازیابی‌شده
    Config loadedConfig;

    if (hasName && !authorName.empty()) {
        if (!loadedConfig.setAuthor(authorName, authorEmail)) {
            return false;
        }
    }

    if (hasRemotePath) {
        if (!loadedConfig.setRemotePath(remotePath)) {
            return false;
        }
    }

    config = loadedConfig;

    return true;
}

bool ConfigStorage::configExists() const {
    return FileManager::isFile(configPath);
}
