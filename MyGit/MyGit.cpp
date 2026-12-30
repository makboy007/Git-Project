
#include "../Core/Config.h"
#include "../Core/Repository.h"

#include "../Storage/ConfigStorage.h"
#include "../Storage/RepositoryStorage.h"

#include "../Services/ConfigService.h"
#include "../Services/RepositoryService.h"
#include "../Services/WorkspaceService.h"
#include "../Services/StagingService.h"
#include "../Services/CommitService.h"
#include "../Services/RestoreService.h"

#include "../View/CLI.h"

int main() {

    // =========================================
    // Core Objects
    // =========================================

    Config config;
    Repository repository;


    // =========================================
    // Storage Objects
    // =========================================

    ConfigStorage configStorage(".");
    RepositoryStorage repositoryStorage(".");


    // =========================================
    // Service Objects
    // =========================================

    ConfigService configService(
        config,
        configStorage
    );

    RepositoryService repositoryService(
        repository,
        repositoryStorage
    );

    WorkspaceService workspaceService(
        repository,
        "."
    );

    StagingService stagingService(
        repository,
        workspaceService,
        "."
    );

    CommitService commitService(
        repository,
        repositoryService,
        stagingService
    );

    RestoreService restoreService(
        repository,
        repositoryStorage,
        stagingService,
        "."
    );


    // =========================================
    // CLI
    // =========================================

    CLI cli(
        configService,
        repositoryService,
        workspaceService,
        stagingService,
        commitService,
        restoreService
    );


    // =========================================
    // Start Application
    // =========================================

    cli.run();

    return 0;
}
