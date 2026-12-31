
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
#include "../Services/HistoryService.h"
#include "../Services/BranchService.h"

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

    HistoryService historyService(repository);

    // Branch service
    BranchService branchService(
        repository,
        repositoryService,
        repositoryStorage,
        workspaceService,
        stagingService,
        restoreService
    );

    // CLI
    CLI cli(
        configService,
        repositoryService,
        workspaceService,
        stagingService,
        commitService,
        restoreService,
        historyService,
        branchService
    );

    // Start the application
    cli.run();

    return 0;
}

