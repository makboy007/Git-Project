#ifndef REMOTE_STORAGE_H
#define REMOTE_STORAGE_H

#include <string>

using namespace std;

class RemoteStorage {

private:

    // بررسی معتبر بودن مسیر
    bool isValidPath(const string& path) const;

    // بررسی معتبر بودن شناسه یا نام شاخه
    bool isValidIdentifier(const string& value) const;

    // بررسی خالی بودن پوشه
    bool isDirectoryEmpty(const string& path) const;

    // کپی بازگشتی یک پوشه
    bool copyDirectory(
        const string& sourcePath,
        const string& destinationPath
    ) const;

public:

    RemoteStorage();

    // بررسی وجود یک مخزن معتبر
    bool isRepository(const string& path) const;

    // کپی اطلاعات پوشه .mygit یک مخزن
    bool copyRepository(
        const string& sourcePath,
        const string& destinationPath
    ) const;

    // کپی اطلاعات یک کامیت
    bool copyCommit(
        const string& sourcePath,
        const string& destinationPath,
        const string& commitId
    ) const;

    // کپی اطلاعات یک شاخه
    bool copyBranch(
        const string& sourcePath,
        const string& destinationPath,
        const string& branchName
    ) const;

    // آماده‌سازی یک مخزن ریموت خالی
    bool prepareRemote(const string& path) const;

    // بررسی وجود کامیت در مخزن
    bool hasCommit(const string& repositoryPath, const string& commitId) const;

    // دریافت HEAD یک شاخه از مخزن
    bool getBranchHead(const string& repositoryPath,
        const string& branchName, string& commitId) const;

    // ایجاد یا به‌روزرسانی اطلاعات شاخه با حفظ فراداده مبدأ
    bool updateBranch(const string& sourcePath,
        const string& destinationPath, const string& branchName) const;

    // بررسی وجود شاخه در مخزن
    bool hasBranch(const string& repositoryPath, const string& branchName) const;

    // دریافت اطلاعات والد و نقطه انشعاب شاخه
    bool getBranchInfo(const string& repositoryPath, const string& branchName,
        string& parentBranchName, string& forkCommitId) const;

    // دریافت شناسه کامیت والد
    bool getCommitParentId(const string& repositoryPath, const string& commitId,
        string& parentCommitId) const;



    // تغییر HEAD شاخه بدون تغییر اطلاعات والد و نقطه انشعاب
    bool setBranchHead(
        const string& repositoryPath,
        const string& branchName,
        const string& newHead
    ) const;

};

#endif