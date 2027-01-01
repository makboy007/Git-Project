#include "RemoteService.h"

#include <filesystem>

namespace fs = std::filesystem;

RemoteService::RemoteService(
    ConfigService& configService,
    RepositoryService& repositoryService,
    Repository& repository,
    WorkspaceService& workspaceService,
    StagingService& stagingService,
    RestoreService& restoreService,
    RemoteStorage& remoteStorage,
    const string& initialProjectPath
)
    : configService(configService),
      repositoryService(repositoryService),
      repository(repository),
      workspaceService(workspaceService),
      stagingService(stagingService),
      restoreService(restoreService),
      remoteStorage(remoteStorage),
      activeProjectPath(initialProjectPath) {
}

bool RemoteService::isValidPath(const string& path) const {
    return !path.empty() &&
        path.find('\n') == string::npos &&
        path.find('\r') == string::npos;
}

void RemoteService::changeActiveProjectPath(const string& path) {
    configService.setProjectPath(path);
    repositoryService.setProjectPath(path);
    workspaceService.setWorkspacePath(path);
    stagingService.setWorkspacePath(path);
    restoreService.setWorkspacePath(path);
    activeProjectPath = path;
}

bool RemoteService::restorePreviousProject(const string& previousPath) {
    changeActiveProjectPath(previousPath);
    bool repositoryLoaded = repositoryService.load();
    bool configLoaded = configService.loadConfig();
    return repositoryLoaded && configLoaded;
}

bool RemoteService::setRemote(const string& path) {
    if (!isValidPath(path)) {
        return false;
    }

    return configService.setRemotePath(path);
}

bool RemoteService::hasRemote() const {
    return configService.hasRemote();
}

const string& RemoteService::getRemotePath() const {
    return configService.getRemotePath();
}

bool RemoteService::removeRemote() {
    if (!configService.hasRemote()) {
        return false;
    }

    return configService.clearRemotePath();
}

bool RemoteService::cloneRepository(
    const string& sourcePath,
    const string& destinationPath
) {
    if (!isValidPath(sourcePath) || !isValidPath(destinationPath)) {
        return false;
    }

    try {
        fs::path source = fs::absolute(sourcePath).lexically_normal();
        fs::path destination = fs::absolute(destinationPath).lexically_normal();

        if (source == destination || !remoteStorage.isRepository(source.string())) {
            return false;
        }

        // مقصد باید وجود نداشته باشد یا خالی باشد.
        if (fs::exists(destination) &&
            (!fs::is_directory(destination) ||
             fs::directory_iterator(destination) != fs::directory_iterator())) {
            return false;
        }

        if (!remoteStorage.copyRepository(source.string(), destination.string())) {
            return false;
        }

        const string previousPath = activeProjectPath;
        changeActiveProjectPath(destination.string());

        // ابتدا اطلاعات مخزن و تنظیمات کپی‌شده بارگذاری می‌شوند.
        if (!repositoryService.load() || !configService.loadConfig()) {
            restorePreviousProject(previousPath);
            fs::remove_all(destination);
            return false;
        }

        // طبق صورت پروژه، شاخه main مبنای Working Area کلون‌شده است.
        if (!repository.hasBranch("main") ||
            !repositoryService.checkoutBranch("main")) {
            restorePreviousProject(previousPath);
            fs::remove_all(destination);
            return false;
        }

        // آخرین کامیت شاخه main را در Working Area بازیابی می‌کنیم.
        Commit* mainCommit = repository.getCurrentCommit();
        if (mainCommit != nullptr &&
            !restoreService.checkoutCommitFiles(mainCommit)) {
            restorePreviousProject(previousPath);
            fs::remove_all(destination);
            return false;
        }

        // مسیر مبدأ به عنوان ریموت مخزن جدید ثبت می‌شود.
        if (!configService.setRemotePath(source.string())) {
            restorePreviousProject(previousPath);
            fs::remove_all(destination);
            return false;
        }

        return true;
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}


// --------------------------------------------------
// Push
// --------------------------------------------------

bool RemoteService::push(const string& branchName) {
    if (!configService.hasRemote() || !isValidPath(branchName))
        return false;

    if (!repository.hasBranch(branchName))
        return false;

    string remotePath = configService.getRemotePath();
    fs::path remote = fs::absolute(remotePath).lexically_normal();
    fs::path local = fs::absolute(activeProjectPath).lexically_normal();
    if (remote == local) return false;

    try {
        // مقصد باید مخزن معتبر یا پوشه خالی/ناموجود باشد.
        if (!fs::exists(remote) ||
            (fs::is_directory(remote) &&
             fs::directory_iterator(remote) == fs::directory_iterator())) {
            if (!remoteStorage.prepareRemote(remote.string())) return false;
        }
        else if (!remoteStorage.isRepository(remote.string())) {
            return false;
        }

        string localHead;
        if (!repository.getHeadCommitId(branchName, localHead)) return false;

        string remoteHead;
        bool remoteBranchExists = remoteStorage.getBranchHead(
            remote.string(), branchName, remoteHead
        );

        // اگر شاخه ریموت وجود ندارد، کامیت‌های شاخه محلی از ابتدا ارسال می‌شوند.
        // در غیر این صورت باید HEAD ریموت در زنجیره والدهای شاخه محلی باشد.
        string* pending = nullptr;
        int count = 0;
        string cursor = localHead;
        bool foundCommon = remoteHead.empty() || !remoteBranchExists;

        while (!cursor.empty()) {
            if (remoteStorage.hasCommit(remote.string(), cursor)) {
                if (cursor == remoteHead || remoteHead.empty()) {
                    foundCommon = true;
                    break;
                }
            }

            Commit* commit = repository.getCommit(cursor);
            if (commit == nullptr) {
                delete[] pending;
                return false;
            }

            string parent = commit->getParentCommitId();
            string* grown = new string[count + 1];
            for (int i = 0; i < count; ++i) grown[i] = pending[i];
            grown[count++] = cursor;
            delete[] pending;
            pending = grown;

            if (!remoteHead.empty() && cursor == remoteHead) {
                foundCommon = true;
                break;
            }
            cursor = parent;
            if (count > repository.getCommitCount()) {
                delete[] pending;
                return false;
            }
        }

        // وجود HEAD ریموت خارج از تاریخچه شاخه محلی به معنی non-fast-forward است.
        if (!remoteHead.empty()) {
            foundCommon = false;
            cursor = localHead;
            int checked = 0;
            while (!cursor.empty() && checked <= repository.getCommitCount()) {
                if (cursor == remoteHead) { foundCommon = true; break; }
                Commit* c = repository.getCommit(cursor);
                if (c == nullptr) break;
                cursor = c->getParentCommitId();
                ++checked;
            }
        }

        if (!foundCommon) {
            delete[] pending;
            return false;
        }

        // pending از جدید به قدیم جمع شده؛ ارسال از قدیم به جدید انجام می‌شود.
        for (int i = count - 1; i >= 0; --i) {
            if (!remoteStorage.hasCommit(remote.string(), pending[i]) &&
                !remoteStorage.copyCommit(local.string(), remote.string(), pending[i])) {
                delete[] pending;
                return false;
            }
        }
        delete[] pending;

        // اطلاعات والد و نقطه انشعاب شاخه نیز از مخزن محلی کپی می‌شود.
        if (!remoteBranchExists) {
            if (!remoteStorage.copyBranch(local.string(), remote.string(), branchName))
                return false;
        }
        else if (!remoteStorage.updateBranch(local.string(), remote.string(), branchName)) {
            return false;
        }

        return true;
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}


// --------------------------------------------------
// Pull
// --------------------------------------------------

bool RemoteService::pull(const string& branchName) {
    if (!configService.hasRemote() || !isValidPath(branchName) ||
        repository.isDetachedHead()) {
        return false;
    }

    string remotePath = configService.getRemotePath();
    fs::path remote = fs::absolute(remotePath).lexically_normal();
    fs::path local = fs::absolute(activeProjectPath).lexically_normal();
    if (remote == local || !remoteStorage.isRepository(remote.string()))
        return false;

    // دریافت فقط در صورت تمیز بودن کامل Working Area و Staging مجاز است.
    MyArrayList<WorkspaceFileStatus> changes;
    if (!workspaceService.getChangedFiles(changes) ||
        changes.size() != 0 || stagingService.hasStagedChanges()) {
        return false;
    }

    if (!remoteStorage.hasBranch(remote.string(), branchName))
        return false;

    string remoteHead;
    if (!remoteStorage.getBranchHead(remote.string(), branchName, remoteHead) ||
        remoteHead.empty()) {
        return false;
    }

    string localHead;
    bool localBranchExists = repository.hasBranch(branchName);
    if (localBranchExists && !repository.getHeadCommitId(branchName, localHead))
        return false;

    // اگر شاخه محلی وجود دارد، HEAD محلی باید در تاریخچه ریموت باشد.
    // در غیر این صورت کامیت ارسال‌نشده محلی وجود دارد و Pull رد می‌شود.
    string* pending = nullptr;
    int pendingCount = 0;
    string cursor = remoteHead;
    bool foundLocalHead = localHead.empty();

    while (!cursor.empty()) {
        if (!localHead.empty() && cursor == localHead) {
            foundLocalHead = true;
            break;
        }

        string parent;
        if (!remoteStorage.getCommitParentId(remote.string(), cursor, parent)) {
            delete[] pending;
            return false;
        }

        // فقط کامیت‌هایی که هنوز در مخزن محلی نیستند دریافت می‌شوند.
        if (!repository.hasCommit(cursor)) {
            string* grown = new string[pendingCount + 1];
            for (int i = 0; i < pendingCount; ++i) grown[i] = pending[i];
            grown[pendingCount++] = cursor;
            delete[] pending;
            pending = grown;
        }
        else if (localHead.empty()) {
            // برای شاخه جدید، وجود کامیت در مخزن کافی است؛ زنجیره تا ریشه پیمایش می‌شود.
        }

        cursor = parent;
        if (pendingCount > 1000000) {
            delete[] pending;
            return false;
        }
    }

    if (!foundLocalHead) {
        delete[] pending;
        return false;
    }

    // کامیت‌ها از قدیمی به جدید کپی می‌شوند.
    for (int i = pendingCount - 1; i >= 0; --i) {
        if (!remoteStorage.hasCommit(local.string(), pending[i]) &&
            !remoteStorage.copyCommit(remote.string(), local.string(), pending[i])) {
            delete[] pending;
            return false;
        }
    }
    delete[] pending;

    // شاخه‌ای که در مخزن محلی وجود ندارد، با اطلاعات والد و نقطه انشعاب ساخته می‌شود.
    if (!localBranchExists) {
        string parentBranch;
        string forkCommit;
        if (!remoteStorage.getBranchInfo(remote.string(), branchName,
            parentBranch, forkCommit)) {
            return false;
        }

        if (parentBranch.empty() || !repository.hasBranch(parentBranch) ||
            !repository.hasCommit(forkCommit) ||
            !repositoryService.createBranch(branchName, parentBranch, forkCommit)) {
            return false;
        }

        // پس از ایجاد شاخه، HEAD آن روی آخرین کامیت ریموت قرار می‌گیرد.
        if (!remoteStorage.updateBranch(remote.string(), local.string(), branchName))
            return false;
    }
    else {
        if (!remoteStorage.updateBranch(remote.string(), local.string(), branchName))
            return false;
    }

    // اطلاعات روی دیسک دوباره بارگذاری می‌شوند تا BST و BranchTree به‌روز شوند.
    if (!repositoryService.load())
        return false;

    // اگر شاخه دریافت‌شده فعال است، فایل‌های Working Area نیز به‌روز می‌شوند.
    if (repository.getCurrentBranchName() == branchName) {
        if (!repositoryService.checkoutBranch(branchName))
            return false;

        Commit* newHead = repository.getCurrentCommit();
        if (newHead != nullptr && !restoreService.checkoutCommitFiles(newHead))
            return false;
    }

    return true;
}
