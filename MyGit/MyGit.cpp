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
#include "../Services/RemoteService.h"

#include "../View/CLI.h"

int main() {
    Config config;
    Repository repository;

    ConfigStorage configStorage(".");
    RepositoryStorage repositoryStorage(".");

    ConfigService configService(config, configStorage);
    RepositoryService repositoryService(repository, repositoryStorage);

    // ???? ????? ?????? ???? ?????
    RemoteService remoteService(configService);

    WorkspaceService workspaceService(repository, ".");

    StagingService stagingService(
        repository,
        workspaceService,
        repositoryService,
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

    BranchService branchService(
        repository,
        repositoryService,
        repositoryStorage,
        workspaceService,
        stagingService,
        restoreService
    );

    MergeService mergeService(
        repository,
        repositoryService,
        workspaceService,
        stagingService,
        commitService,
        restoreService,
        configService
    );

    // ???? CLI ????? ?? ????? ?????
    CLI cli(
        configService,
        repositoryService,
        workspaceService,
        stagingService,
        commitService,
        restoreService,
        historyService,
        branchService,
        mergeService,
        remoteService
    );

    cli.run();

    return 0;
}