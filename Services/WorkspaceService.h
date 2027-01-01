
#ifndef WORKSPACE_SERVICE_H
#define WORKSPACE_SERVICE_H

#include <string>

#include "../Core/Repository.h"
#include "../DataStructures/MyArrayList.h"

// وضعیت فایل در Working Area
enum class WorkspaceChangeType {
    UNTRACKED,
    MODIFIED,
    DELETED
};

// اطلاعات مربوط به وضعیت یک فایل

struct WorkspaceFileStatus {

    std::string path;
    WorkspaceChangeType changeType;
    std::string contentHash;

    WorkspaceFileStatus()
        : path(""),
        changeType(WorkspaceChangeType::UNTRACKED),
        contentHash("") {
    }

    WorkspaceFileStatus(
        const std::string& filePath,
        WorkspaceChangeType type,
        const std::string& hash = ""
    )
        : path(filePath),
        changeType(type),
        contentHash(hash) {
    }
};


class WorkspaceService {

private:

    Repository& repository;
    std::string workspacePath;

    // بررسی معتبر بودن مسیر نسبی
    bool isValidRelativePath(
        const std::string& path
    ) const;

public:

    WorkspaceService(
        Repository& repository,
        const std::string& workspacePath
    );

    // محاسبه هش محتوای فایل
    bool getFileHash(
        const std::string& relativePath,
        std::string& hash
    ) const;

    // بررسی تغییر یک فایل رهگیری‌شده
    bool isFileModified(
        const std::string& relativePath,
        bool& modified
    ) const;

    // بررسی فایل‌های Working Area
    bool scanWorkspace(
        MyArrayList<WorkspaceFileStatus>& results
    ) const;

    // دریافت فایل‌های دارای تغییر
    bool getChangedFiles(
        MyArrayList<WorkspaceFileStatus>& results
    ) const;



    // نوشتن محتوای جدید در فایل Workspace
    bool writeFileContent(
        const std::string& relativePath,
        const std::string& content
    ) const;

    // حذف فایل از Workspace
    bool deleteWorkspaceFile(
        const std::string& relativePath
    ) const;


    // تغییر مسیر Working Area پس از Clone
    void setWorkspacePath(const std::string& workspacePath);
};

#endif
