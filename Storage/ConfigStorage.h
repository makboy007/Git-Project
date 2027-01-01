#ifndef CONFIG_STORAGE_H
#define CONFIG_STORAGE_H

#include "../Core/IConfigDataSource.h"
#include <string>

using namespace std;

class ConfigStorage : public IConfigDataSource {
private:
    string configPath;

public:
    explicit ConfigStorage(const string& projectPath = ".");

    void setProjectPath(const string& projectPath) override;

    bool saveConfig(const Config& config) const override;

    bool loadConfig(Config& config) const override;

    bool configExists() const override;
};

#endif