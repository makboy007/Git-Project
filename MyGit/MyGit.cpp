#include "../Core/Config.h"
#include "../Core/Repository.h"

#include "../Storage/ConfigStorage.h"
#include "../Storage/RepositoryStorage.h"
#include "../Storage/RemoteStorage.h"
#include "../Storage/PullRequestStorage.h"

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
#include "../Services/PullRequestService.h"
#include "../Services/RevertService.h"

#include "../View/CLI.h"

int main() {
    Config config;
    Repository repository;

    ConfigStorage configStorage(".");
    RepositoryStorage repositoryStorage(".");
    RemoteStorage remoteStorage;
    PullRequestStorage pullRequestStorage(".");

    ConfigService configService(config, configStorage);
    RepositoryService repositoryService(repository, repositoryStorage);

    WorkspaceService workspaceService(repository, ".");
    StagingService stagingService(
        repository, workspaceService, repositoryService, "."
    );

    CommitService commitService(
        repository, repositoryService, stagingService
    );

    RestoreService restoreService(
        repository, repositoryStorage, stagingService, "."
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

    RemoteService remoteService(
        configService,
        repositoryService,
        repository,
        workspaceService,
        stagingService,
        restoreService,
        remoteStorage,
        "."
    );

    PullRequestService pullRequestService(
        configService,
        pullRequestStorage,
        remoteStorage
    );

    RevertService revertService(
        repositoryService,
        workspaceService,
        stagingService,
        commitService,
        configService
    );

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
        remoteService,
        pullRequestService,
        revertService
    );

    cli.run();
    return 0;
}
