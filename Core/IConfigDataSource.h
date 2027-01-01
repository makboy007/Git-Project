#ifndef ICONFIG_DATA_SOURCE_H
#define ICONFIG_DATA_SOURCE_H

#include "Config.h"

class IConfigDataSource {
public:
    virtual ~IConfigDataSource() = default;

    virtual void setProjectPath(const std::string& projectPath) = 0;

    virtual bool saveConfig(const Config& config) const = 0;

    virtual bool loadConfig(Config& config) const = 0;

    virtual bool configExists() const = 0;
};

#endif