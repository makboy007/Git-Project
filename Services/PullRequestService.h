
#ifndef PULL_REQUEST_SERVICE_H
#define PULL_REQUEST_SERVICE_H

#include <string>

#include "ConfigService.h"
#include "../Storage/PullRequestStorage.h"
#include "../Storage/RemoteStorage.h"

using namespace std;

class PullRequestService {
private:
    ConfigService& configService;
    PullRequestStorage& pullRequestStorage;
    RemoteStorage& remoteStorage;

    // بررسی شرط Fast-Forward
    bool isFastForward(
        const string& remotePath,
        const string& sourceBranch,
        const string& targetBranch
    ) const;

public:
    PullRequestService(
        ConfigService& configService,
        PullRequestStorage& pullRequestStorage,
        RemoteStorage& remoteStorage
    );

    // ایجاد درخواست ادغام
    bool create(
        const string& sourceBranch,
        const string& targetBranch,
        const string& title
    );

    // نمایش درخواست‌ها
    bool list() const;

    // رد درخواست
    bool reject(int id);

    // پذیرش درخواست
    bool accept(int id);
};

#endif
