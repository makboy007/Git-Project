
#ifndef COMMIT_SERVICE_H
#define COMMIT_SERVICE_H

#include <string>

#include "../Core/Repository.h"
#include "../Algorithms/Hasher.h"
#include "RepositoryService.h"
#include "StagingService.h"

class CommitService {

private:

    Repository& repository;
    RepositoryService& repositoryService;
    StagingService& stagingService;

public:

    CommitService(
        Repository& repository,
        RepositoryService& repositoryService,
        StagingService& stagingService
    );

    // ساخت و ذخیره یک Commit جدید
    bool createCommit(
        const std::string& message,
        const std::string& authorName,
        const std::string& authorEmail,
        std::string& createdCommitId
    );
};

#endif
