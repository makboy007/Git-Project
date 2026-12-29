
#include "../Core/Config.h"
#include "../Core/Repository.h"

#include "../Storage/ConfigStorage.h"
#include "../Storage/RepositoryStorage.h"

#include "../Services/ConfigService.h"
#include "../Services/RepositoryService.h"

#include "../View/CLI.h"

int main() {

    // Core objects
    Config config;
    Repository repository;

    // Storage objects
    ConfigStorage configStorage(".");
    RepositoryStorage repositoryStorage(".");

    // Service objects
    ConfigService configService(
        config,
        configStorage
    );

    RepositoryService repositoryService(
        repository,
        repositoryStorage
    );

    // CLI
    CLI cli(
        configService,
        repositoryService
    );

    // Start the application
    cli.run();

    return 0;
}
