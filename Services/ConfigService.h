#ifndef CONFIG_SERVICE_H
#define CONFIG_SERVICE_H

#include "../Core/Config.h"
#include "../Core/IConfigDataSource.h"

#include <string>

class ConfigService {
private:
    Config& config;
    IConfigDataSource& dataSource;


public:

    ConfigService(
        Config& config,
        IConfigDataSource& dataSource
    );

    bool registerUser(
        const std::string& name,
        const std::string& email
    );

    bool loadConfig();

    bool hasRegisteredUser() const;

    const std::string& getAuthorName() const;

    const std::string& getAuthorEmail() const;

};

#endif