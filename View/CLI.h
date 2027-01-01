
#ifndef CLI_H
#define CLI_H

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

#include <string>

class CLI {

private:

    ConfigService& configService;
    RepositoryService& repositoryService;

    WorkspaceService& workspaceService;
    StagingService& stagingService;
    CommitService& commitService;
    RestoreService& restoreService;
    HistoryService& historyService;
    BranchService& branchService;
    MergeService& mergeService;
    RemoteService& remoteService;
    PullRequestService& pullRequestService;
    RevertService& revertService;

    bool repositoryReady;

    bool tokenize(
        const std::string& command,
        std::string tokens[],
        int maxTokens,
        int& tokenCount
    ) const;

    bool executeCommand(
        const std::string& command
    );

    void showHelp() const;

    void showStatus() const;

public:

    CLI(
        ConfigService& configService,
        RepositoryService& repositoryService,
        WorkspaceService& workspaceService,
        StagingService& stagingService,
        CommitService& commitService,
        RestoreService& restoreService,
        HistoryService& historyService,
        BranchService& branchService,
        MergeService& mergeService,
        RemoteService& remoteService,
        PullRequestService& pullRequestService,
        RevertService& revertService
    );

    void run();
};

#endif
