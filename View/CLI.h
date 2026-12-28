
#ifndef CLI_H
#define CLI_H

#include "../Services/ConfigService.h"
#include "../Services/RepositoryService.h"

#include <string>

class CLI {
private:
    ConfigService& configService;
    RepositoryService& repositoryService;

    bool repositoryReady;

    bool tokenize(
        const std::string& command,
        std::string tokens[],
        int maxTokens,
        int& tokenCount
    ) const;

    bool executeCommand(const std::string& command);

    void showHelp() const;

public:
    CLI(
        ConfigService& configService,
        RepositoryService& repositoryService
    );

    void run();
};

#endif
