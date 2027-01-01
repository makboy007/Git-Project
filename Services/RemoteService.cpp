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
