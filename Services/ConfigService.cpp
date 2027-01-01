
#include "ConfigService.h"

ConfigService::ConfigService(
    Config& config,
    IConfigDataSource& dataSource
)
    : config(config), dataSource(dataSource) {
}

bool ConfigService::registerUser(
    const std::string& name,
    const std::string& email
) {
    if (!config.setAuthor(name, email)) {
        return false;
    }

    return dataSource.saveConfig(config);
}

bool ConfigService::loadConfig() {
    return dataSource.loadConfig(config);
}

bool ConfigService::hasRegisteredUser() const {
    return config.hasAuthor();
}

const std::string& ConfigService::getAuthorName() const {
    return config.getAuthorName();
}

const std::string& ConfigService::getAuthorEmail() const {
    return config.getAuthorEmail();
}

bool ConfigService::setRemotePath(const std::string& path) {

    if (!config.setRemotePath(path)) {
        return false;
    }

    return dataSource.saveConfig(config);
}

const std::string& ConfigService::getRemotePath() const {
    return config.getRemotePath();
}

bool ConfigService::hasRemote() const {
    return config.hasRemote();
}

bool ConfigService::clearRemotePath() {

    config.clearRemotePath();

    return dataSource.saveConfig(config);
}


void ConfigService::setProjectPath(const std::string& projectPath) {
    dataSource.setProjectPath(projectPath);
}
