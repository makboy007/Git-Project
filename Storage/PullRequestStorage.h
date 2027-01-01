
#ifndef PULL_REQUEST_STORAGE_H
#define PULL_REQUEST_STORAGE_H

#include <string>
#include "../Core/PullRequest.h"

using namespace std;

class PullRequestStorage {
private:
    string repositoryPath;

    string getRequestPath(int id) const;

public:
    explicit PullRequestStorage(const string& projectPath = ".");

    void setProjectPath(const string& projectPath);

    // ذخیره درخواست ادغام
    bool save(const PullRequest& request) const;

    // بارگذاری یک درخواست
    bool load(int id, PullRequest& request) const;

    // تغییر وضعیت درخواست
    bool updateStatus(int id, const string& status) const;

    // دریافت شناسه تمام درخواست‌ها
    bool getRequestIds(int*& ids, int& count) const;

    // دریافت شناسه بعدی
    int getNextId() const;
};

#endif
