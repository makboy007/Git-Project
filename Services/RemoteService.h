#ifndef REMOTE_SERVICE_H
#define REMOTE_SERVICE_H

#include <string>

#include "ConfigService.h"
#include "RepositoryService.h"
#include "WorkspaceService.h"
#include "StagingService.h"
#include "RestoreService.h"
#include "../Core/Repository.h"
#include "../Storage/RemoteStorage.h"

using namespace std;

class RemoteService {
private:
    ConfigService& configService;
    RepositoryService& repositoryService;
    Repository& repository;
    WorkspaceService& workspaceService;
    StagingService& stagingService;
    RestoreService& restoreService;
    RemoteStorage& remoteStorage;

    string activeProjectPath;

    bool isValidPath(const string& path) const;
    void changeActiveProjectPath(const string& path);
    bool restorePreviousProject(const string& previousPath);

public:
    RemoteService(
        ConfigService& configService,
        RepositoryService& repositoryService,
        Repository& repository,
        WorkspaceService& workspaceService,
        StagingService& stagingService,
        RestoreService& restoreService,
        RemoteStorage& remoteStorage,
        const string& initialProjectPath = "."
    );

    // تنظیم مسیر مخزن ریموت
    bool setRemote(const string& path);

    // بررسی وجود ریموت
    bool hasRemote() const;

    // دریافت مسیر ریموت
    const string& getRemotePath() const;

    // حذف مسیر ریموت
    bool removeRemote();

    // کپی مخزن ریموت و انتقال محیط برنامه به مخزن جدید
    bool cloneRepository(
        const string& sourcePath,
        const string& destinationPath
    );

    // ارسال کامیت‌های جدید یک شاخه به مخزن ریموت
    bool push(const string& branchName);

    // دریافت تغییرات یک شاخه از مخزن ریموت
    bool pull(const string& branchName);
};

#endif
