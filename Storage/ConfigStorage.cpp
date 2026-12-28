#include "ConfigStorage.h"

#include "FileManager.h"

ConfigStorage::ConfigStorage(const string& projectPath) {
    configPath = projectPath + "/.mygit/config";
}

bool ConfigStorage::saveConfig(const Config& config) const {

    if (!config.hasAuthor()) {
        return false;
    }

    string content;

    content += "authorName=" + config.getAuthorName() + "\n";
    content += "authorEmail=" + config.getAuthorEmail() + "\n";

    return FileManager::writeFile(configPath, content);
}

bool ConfigStorage::loadConfig(Config& config) const {

    string content;

    if (!FileManager::readFile(configPath, content)) {
        return false;
    }

    string authorName;
    string authorEmail;

    size_t namePosition = content.find("authorName=");
    size_t emailPosition = content.find("authorEmail=");

    if (namePosition == string::npos ||
        emailPosition == string::npos) {
        return false;
    }

    namePosition += string("authorName=").length();
    emailPosition += string("authorEmail=").length();

    size_t nameEnd = content.find('\n', namePosition);
    size_t emailEnd = content.find('\n', emailPosition);

    authorName = content.substr(
        namePosition,
        nameEnd == string::npos
        ? string::npos
        : nameEnd - namePosition
    );

    authorEmail = content.substr(
        emailPosition,
        emailEnd == string::npos
        ? string::npos
        : emailEnd - emailPosition
    );

    return config.setAuthor(authorName, authorEmail);
}

bool ConfigStorage::configExists() const {
    return FileManager::isFile(configPath);
}