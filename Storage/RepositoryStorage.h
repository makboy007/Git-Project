#ifndef REPOSITORY_STORAGE_H
#define REPOSITORY_STORAGE_H

#include <string>
#include <ctime>
#include "../Core/Commit.h"

using namespace std;

class RepositoryStorage {
private:
    string repositoryPath;

    // ساخت مسیر پوشه یک کامیت
    string getCommitDirectory(const string& commitId) const;

    // بررسی معتبر بودن شناسه
    bool isValidIdentifier(const string& id) const;

public:
    // مسیر پوشه اصلی پروژه را دریافت می‌کند.
    // پوشه مخزن داخل آن با نام .mygit ساخته می‌شود.
    explicit RepositoryStorage(const string& projectPath = ".");

    // ایجاد ساختار اولیه مخزن
    bool initialize(const string& initialBranchName);

    // بررسی وجود مخزن
    bool isInitialized() const;

    // ذخیره اطلاعات کامیت
    bool saveCommit(const Commit& commit) const;

    // بازیابی کامیت از روی شناسه
    // در صورت موفقیت، حافظه Commit به خروجی اختصاص داده می‌شود.
    bool loadCommit(const string& commitId, Commit*& output) const;

    // بررسی وجود یک کامیت ذخیره‌شده
    bool commitExists(const string& commitId) const;

    // به‌روزرسانی HEAD یک شاخه
    bool updateBranchHead(
        const string& branchName,
        const string& commitId
    ) const;
};

#endif