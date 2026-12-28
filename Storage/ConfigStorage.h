#ifndef CONFIG_STORAGE_H
#define CONFIG_STORAGE_H

#include <string>

#include "../Core/Config.h"

using namespace std;

class ConfigStorage {

private:
    string configPath;

public:
    explicit ConfigStorage(const string& projectPath = ".");

    bool saveConfig(const Config& config) const;

    bool loadConfig(Config& config) const;

    bool configExists() const;
};

#endif