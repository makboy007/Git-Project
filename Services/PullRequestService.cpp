
#include "PullRequestService.h"

#include <iostream>

PullRequestService::PullRequestService(
    ConfigService& configService,
    PullRequestStorage& pullRequestStorage,
    RemoteStorage& remoteStorage
)
    : configService(configService),
    pullRequestStorage(pullRequestStorage),
    remoteStorage(remoteStorage) {
}

bool PullRequestService::isFastForward(
    const string& remotePath,
    const string& sourceBranch,
    const string& targetBranch
) const {
    string sourceHead;
    string targetHead;

    if (!remoteStorage.getBranchHead(
        remotePath, sourceBranch, sourceHead) ||
        !remoteStorage.getBranchHead(
            remotePath, targetBranch, targetHead)) {
        return false;
    }

    if (sourceHead.empty() || targetHead.empty()) {
        return false;
    }

    string current = sourceHead;
    int checked = 0;

    while (!current.empty()) {
        if (current == targetHead) {
            return true;
        }

        string parent;

        if (!remoteStorage.getCommitParentId(
            remotePath, current, parent)) {
            return false;
        }

        current = parent;
        checked++;

        if (checked > 1000000) {
            return false;
        }
    }

    return false;
}

bool PullRequestService::create(
    const string& sourceBranch,
    const string& targetBranch,
    const string& title
) {
    if (!configService.hasRemote() ||
        sourceBranch.empty() ||
        targetBranch.empty() ||
        title.empty() ||
        sourceBranch == targetBranch) {
        return false;
    }

    string remotePath = configService.getRemotePath();

    // تنظیم مسیر ذخیره‌سازی درخواست‌ها روی مخزن ریموت
    pullRequestStorage.setProjectPath(remotePath);

    if (!remoteStorage.isRepository(remotePath)) {
        return false;
    }

    // هر دو شاخه باید قبلاً به ریموت ارسال شده باشند.
    if (!remoteStorage.hasBranch(remotePath, sourceBranch) ||
        !remoteStorage.hasBranch(remotePath, targetBranch)) {
        return false;
    }

    // فقط یک درخواست باز مجاز است.
    int* ids = nullptr;
    int count = 0;

    if (!pullRequestStorage.getRequestIds(ids, count)) {
        return false;
    }

    for (int i = 0; i < count; i++) {
        PullRequest request(
            0, "temporary", "temporary", "temporary"
        );

        if (pullRequestStorage.load(ids[i], request) &&
            request.getStatus() == "OPEN") {
            delete[] ids;
            return false;
        }
    }

    delete[] ids;

    // شرط Fast-Forward باید برقرار باشد.
    if (!isFastForward(remotePath, sourceBranch, targetBranch)) {
        return false;
    }

    int id = pullRequestStorage.getNextId();

    PullRequest request(
        id,
        title,
        sourceBranch,
        targetBranch
    );

    return pullRequestStorage.save(request);
}

bool PullRequestService::list() const {
    if (!configService.hasRemote()) {
        return false;
    }

    pullRequestStorage.setProjectPath(configService.getRemotePath());

    int* ids = nullptr;
    int count = 0;

    if (!pullRequestStorage.getRequestIds(ids, count)) {
        return false;
    }

    if (count == 0) {
        cout << "No pull requests found.\n";
        delete[] ids;
        return true;
    }

    cout << "Pull Requests:\n";

    for (int i = 0; i < count; i++) {
        PullRequest request(
            0, "temporary", "temporary", "temporary"
        );

        if (pullRequestStorage.load(ids[i], request)) {
            cout << "ID: " << request.getId() << "\n";
            cout << "Title: " << request.getTitle() << "\n";
            cout << "Source: " << request.getSourceBranch() << "\n";
            cout << "Target: " << request.getTargetBranch() << "\n";
            cout << "Status: " << request.getStatus() << "\n";
            cout << "-------------------------\n";
        }
    }

    delete[] ids;
    return true;
}

bool PullRequestService::reject(int id) {
    if (!configService.hasRemote() || id <= 0) {
        return false;
    }

    pullRequestStorage.setProjectPath(configService.getRemotePath());

    PullRequest request(
        0, "temporary", "temporary", "temporary"
    );

    if (!pullRequestStorage.load(id, request) ||
        request.getStatus() != "OPEN") {
        return false;
    }

    return pullRequestStorage.updateStatus(id, "REJECTED");
}

bool PullRequestService::accept(int id) {
    if (!configService.hasRemote() || id <= 0) {
        return false;
    }

    string remotePath = configService.getRemotePath();

    // تنظیم مسیر ذخیره‌سازی درخواست‌ها روی مخزن ریموت
    pullRequestStorage.setProjectPath(remotePath);

    if (!remoteStorage.isRepository(remotePath)) {
        return false;
    }

    pullRequestStorage.setProjectPath(remotePath);

    PullRequest request(
        0, "temporary", "temporary", "temporary"
    );

    if (!pullRequestStorage.load(id, request) ||
        request.getStatus() != "OPEN") {
        return false;
    }

    // شرط Fast-Forward هنگام پذیرش نیز دوباره بررسی می‌شود.
    if (!isFastForward(
        remotePath,
        request.getSourceBranch(),
        request.getTargetBranch())) {
        return false;
    }

    string sourceHead;

    if (!remoteStorage.getBranchHead(
        remotePath,
        request.getSourceBranch(),
        sourceHead)) {
        return false;
    }

    // انتقال HEAD شاخه مقصد به HEAD شاخه مبدأ
    if (!remoteStorage.setBranchHead(
        remotePath,
        request.getTargetBranch(),
        sourceHead)) {
        return false;
    }

    return pullRequestStorage.updateStatus(id, "MERGED");
}
