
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
#include "../Services/MergeService.h"

#include "../View/CLI.h"

int main() {

    // Core objects
    Config config;
    Repository repository;

    // Storage objects
    ConfigStorage configStorage(".");
    RepositoryStorage repositoryStorage(".");

    // Config service
    ConfigService configService(
        config,
        configStorage
    );

    // Repository service
    RepositoryService repositoryService(
        repository,
        repositoryStorage
    );

    // Workspace service
    WorkspaceService workspaceService(
        repository,
        "."
    );

    // Staging service
    StagingService stagingService(
        repository,
        workspaceService,
        "."
    );

    // Commit service
    CommitService commitService(
        repository,
        repositoryService,
        stagingService
    );

    // Restore service
    RestoreService restoreService(
        repository,
        repositoryStorage,
        stagingService,
        "."
    );

    // History service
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

    // Merge service
    MergeService mergeService(
        repository,
        repositoryService,
        workspaceService,
        stagingService,
        commitService,
        restoreService,
        configService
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
        branchService,
        mergeService
    );

    // Start application
    cli.run();

    return 0;
}

