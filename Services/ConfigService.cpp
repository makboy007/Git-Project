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
