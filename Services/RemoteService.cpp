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
