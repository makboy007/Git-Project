
#ifndef RESTORE_SERVICE_H
#define RESTORE_SERVICE_H

#include <string>

#include "../Core/Repository.h"
#include "../Core/IRepositoryDataSource.h"
#include "StagingService.h"

class RestoreService {

private:

    Repository& repository;
    IRepositoryDataSource& dataSource;
    StagingService& stagingService;
    std::string workspacePath;

    // بررسی معتبر بودن مسیر نسبی فایل
    bool isValidRelativePath(
        const std::string& relativePath
    ) const;

    // دریافت محتوای فیزیکی فایل از Commit
    bool getFileContent(
        const std::string& commitId,
        const TrackedFile& trackedFile,
        std::string& content
    ) const;

    // بازیابی نسخه موجود در آخرین Commit
    bool restoreFromCommit(
        const std::string& relativePath
    ) const;

    // بازیابی وضعیت فایل موجود در Staging
    bool restoreFromStaging(
        const std::string& relativePath,
        const StagingEntry& entry
    ) const;

public:

    RestoreService(
        Repository& repository,
        IRepositoryDataSource& dataSource,
        StagingService& stagingService,
        const std::string& workspacePath
    );

    // بازیابی فایل در Working Area
    bool restoreFile(
        const std::string& relativePath
    ) const;

    // خارج کردن تغییر فایل از Staging
    bool restoreStagedFile(
        const std::string& relativePath
    );

    // جایگزینی کامل فایل‌های Working Area با فایل‌های یک کامیت
    bool checkoutCommitFiles(Commit* targetCommit) const;


    // تغییر مسیر Working Area پس از Clone
    void setWorkspacePath(const std::string& workspacePath);
};

#endif