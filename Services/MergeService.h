
#ifndef MERGE_SERVICE_H
#define MERGE_SERVICE_H

#include <string>
#include <ostream>

#include "../Core/Repository.h"
#include "../Core/MergeState.h"

#include "../Algorithms/LCA.h"
#include "../Algorithms/DiffEngine.h"

#include "RepositoryService.h"
#include "WorkspaceService.h"
#include "StagingService.h"
#include "CommitService.h"
#include "RestoreService.h"
#include "ConfigService.h"

class MergeService {

private:

    Repository& repository;
    RepositoryService& repositoryService;

    WorkspaceService& workspaceService;
    StagingService& stagingService;

    CommitService& commitService;
    RestoreService& restoreService;
    ConfigService& configService;

    MergeState mergeState;

    // خواندن محتوای یک فایل از یک Commit
    bool getFileContent(
        const Commit* commit,
        const std::string& path,
        bool& exists,
        std::string& content
    ) const;

    // اضافه کردن مسیرهای فایل‌های یک Commit
    void collectCommitPaths(
        const Commit* commit,
        MyArrayList<std::string>& paths
    ) const;

    // اضافه کردن مسیر بدون تکرار
    void addUniquePath(
        MyArrayList<std::string>& paths,
        const std::string& path
    ) const;

    // اعمال نتیجه ادغام در Workspace و Staging
    bool applyFileResult(
        const std::string& path,
        bool exists,
        const std::string& content
    );

    // ثبت خودکار Commit ادغام
    bool finishMerge(
        std::ostream& output
    );

    // ذخیره وضعیت فعلی Merge
    bool saveCurrentMergeState() const;

    // بازگرداندن Workspace به Commit مقصد
    bool restoreTargetState();

    // بررسی باقی نماندن نشانگرهای تعارض
    bool containsConflictMarkers(
        const std::string& content
    ) const;

public:

    MergeService(
        Repository& repository,
        RepositoryService& repositoryService,
        WorkspaceService& workspaceService,
        StagingService& stagingService,
        CommitService& commitService,
        RestoreService& restoreService,
        ConfigService& configService
    );

    // ادغام یک شاخه با شاخه فعلی
    bool merge(
        const std::string& sourceBranch,
        std::ostream& output
    );

    // حل تعارض با روش ours، theirs یا manual
    bool resolveConflict(
        const std::string& filePath,
        const std::string& strategy,
        std::ostream& output
    );

    // لغو عملیات Merge
    bool abortMerge(
        std::ostream& output
    );

    // بازیابی Merge نیمه‌کاره پس از اجرای مجدد برنامه
    bool restorePendingMerge(
        std::ostream& output
    );

    // بررسی فعال بودن Merge
    bool hasActiveMerge() const;
};

#endif
