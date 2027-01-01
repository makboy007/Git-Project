#ifndef REVERT_SERVICE_H
#define REVERT_SERVICE_H

#include <string>
#include "RepositoryService.h"
#include "WorkspaceService.h"
#include "StagingService.h"
#include "CommitService.h"
#include "ConfigService.h"

class RevertService {
private:
    RepositoryService& repositoryService;
    WorkspaceService& workspaceService;
    StagingService& stagingService;
    CommitService& commitService;
    ConfigService& configService;

    bool loadFileVersion(
        const Commit* commit,
        const std::string& path,
        std::string& content
    ) const;

public:
    RevertService(
        RepositoryService& repositoryService,
        WorkspaceService& workspaceService,
        StagingService& stagingService,
        CommitService& commitService,
        ConfigService& configService
    );

    bool revert(const std::string& commitId, std::string& newCommitId);
};

#endif
