
#ifndef STAGING_SERVICE_H
#define STAGING_SERVICE_H

#include <string>

#include "../Core/Repository.h"
#include "../Core/StagingArea.h"
#include "../DataStructures/MyArrayList.h"
#include "WorkspaceService.h"

class RepositoryService;

// اطلاعات هر فایل موجود در Staging Area
struct StagedFileStatus {

    std::string path;
    ChangeType changeType;
    std::string contentHash;

    StagedFileStatus()
        : path(""),
        changeType(ChangeType::ADDED),
        contentHash("") {
    }

    StagedFileStatus(
        const std::string& filePath,
        ChangeType type,
        const std::string& hash = ""
    )
        : path(filePath),
        changeType(type),
        contentHash(hash) {
    }
};

class StagingService {

private:

    Repository& repository;
    WorkspaceService& workspaceService;
    RepositoryService& repositoryService;
    std::string workspacePath;

    // بررسی اعتبار مسیر نسبی
    bool isValidRelativePath(
        const std::string& path
    ) const;

    // ذخیره وضعیت فعلی Staging روی دیسک
    bool saveCurrentStaging() const;

public:
    StagingService(
        Repository& repository,
        WorkspaceService& workspaceService,
        RepositoryService& repositoryService,
        const std::string& workspacePath
    );

    // اضافه کردن یک فایل به Staging
    bool addFile(
        const std::string& relativePath
    );

    // اضافه کردن تمام تغییرات Workspace
    bool addAll();

    // ثبت حذف یک فایل در Staging
    bool stageDeletedFile(
        const std::string& relativePath
    );

    // خارج کردن یک فایل از Staging
    bool removeFile(
        const std::string& relativePath
    );

    // خالی کردن کامل Staging
    void clearStaging();

    // دریافت تمام فایل‌های Staging
    bool getStagedFiles(
        MyArrayList<StagedFileStatus>& results
    ) const;

    // بررسی وجود تغییرات Stage شده
    bool hasStagedChanges() const;

    // Read the current working-copy content of a staged, non-deleted file.
    bool readStagedFileContent(const std::string& relativePath,
        std::string& content) const;


    // حذف فایل از Working Area و ثبت حذف آن در Staging
    bool removeTrackedFile(
        const std::string& relativePath
    );

    // دریافت فهرست فایل‌های تحت رهگیری
    bool getTrackedFiles(
        MyArrayList<std::string>& results
    ) const;



    // بررسی ثبت شدن محتوای فعلی فایل در Staging
    bool isFileStagedWithCurrentContent(
        const std::string& relativePath
    ) const;


    // تغییر مسیر Working Area پس از Clone
    void setWorkspacePath(const std::string& workspacePath);
};

#endif
