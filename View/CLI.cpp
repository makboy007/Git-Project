
#include "CLI.h"

#include <iostream>
#include <stdexcept>
#include "../Exceptions/VcsException.h"

CLI::CLI(
    ConfigService& configService,
    RepositoryService& repositoryService,
    WorkspaceService& workspaceService,
    StagingService& stagingService,
    CommitService& commitService,
    RestoreService& restoreService,
    HistoryService& historyService,
    BranchService& branchService,
    MergeService& mergeService,
    RemoteService& remoteService,
    PullRequestService& pullRequestService,
    RevertService& revertService
)
    : configService(configService),
    repositoryService(repositoryService),
    workspaceService(workspaceService),
    stagingService(stagingService),
    commitService(commitService),
    restoreService(restoreService),
    historyService(historyService),
    branchService(branchService),
    mergeService(mergeService),
    remoteService(remoteService),
    pullRequestService(pullRequestService),
    revertService(revertService),
    repositoryReady(false) {
}


// --------------------------------------------------
// Tokenize
// --------------------------------------------------

bool CLI::tokenize(
    const std::string& command,
    std::string tokens[],
    int maxTokens,
    int& tokenCount
) const {

    tokenCount = 0;

    std::string currentToken;
    bool insideQuotes = false;
    bool tokenStarted = false;

    for (char ch : command) {

        if (ch == '"') {

            insideQuotes = !insideQuotes;
            tokenStarted = true;
        }
        else if (ch == ' ' || ch == '\t') {

            if (insideQuotes) {
                currentToken += ch;
            }
            else if (tokenStarted) {

                if (tokenCount >= maxTokens) {
                    return false;
                }

                tokens[tokenCount++] = currentToken;

                currentToken.clear();
                tokenStarted = false;
            }
        }
        else {

            currentToken += ch;
            tokenStarted = true;
        }
    }

    if (insideQuotes) {
        return false;
    }

    if (tokenStarted) {

        if (tokenCount >= maxTokens) {
            return false;
        }

        tokens[tokenCount++] = currentToken;
    }

    return true;
}


// --------------------------------------------------
// Help
// --------------------------------------------------

void CLI::showHelp() const {

    std::cout << "\n";
    std::cout << "========== MyGit Commands ==========\n\n";

    std::cout << "help\n";
    std::cout << "    Display available commands.\n\n";

    std::cout << "exit\n";
    std::cout << "    Exit the program.\n\n";

    std::cout << "git init\n";
    std::cout << "    Initialize a repository.\n\n";

    std::cout << "git register <name> <email>\n";
    std::cout << "    Register repository author.\n\n";

    std::cout << "git status\n";
    std::cout << "    Show workspace changes.\n\n";

    std::cout << "git add <file>\n";
    std::cout << "    Stage a file.\n\n";

    std::cout << "git add .\n";
    std::cout << "    Stage all workspace changes.\n\n";

    std::cout << "git rm <file>\n";
    std::cout << "    Remove a tracked file.\n\n";

    std::cout << "git ls-files\n";
    std::cout << "    List all tracked files.\n\n";

    std::cout << "git commit -m \"message\"\n";
    std::cout << "    Create a new commit.\n\n";

    std::cout << "git restore <file>\n";
    std::cout << "    Restore a file in workspace.\n\n";

    std::cout << "git restore --staged <file>\n";
    std::cout << "    Remove a file from staging.\n\n";

    std::cout << "git log\n";
    std::cout << "    Show commit history.\n\n";

    std::cout << "git show <commitId>\n";
    std::cout << "    Show commit details.\n\n";

    std::cout << "git search \"keyword\"\n";
    std::cout << "    Search commit messages.\n\n";

    std::cout << "git branch [name]\n";
    std::cout << "    List branches or create a branch.\n\n";

    std::cout << "git checkout <branch|commitId>\n";
    std::cout << "    Switch branch or checkout a commit.\n\n";

    std::cout << "git merge <branch>\n";
    std::cout << "    Merge another branch into current branch.\n\n";

    std::cout << "git merge --abort\n";
    std::cout << "    Abort the current merge operation.\n\n";

    std::cout << "git conflict resolve <file> --use <ours|theirs|manual>\n";
    std::cout << "    Resolve a merge conflict.\n\n";

    std::cout << "git revert <commitId>\n";
    std::cout << "    Safely reverse a commit by creating a new commit.\n\n";

    std::cout << "git remote <remote_path>\n";
    std::cout << "    Set the local remote repository path.\n\n";

    std::cout << "git clone <remote_path> <local_path>\n";
    std::cout << "    Clone a repository and switch to the new local repository.\n\n";

    std::cout << "git push <branch_name>\n";
    std::cout << "    Send new commits of a branch to the remote repository.\n\n";

    std::cout << "git pull <branch_name>\n";
    std::cout << "    Receive new commits of a branch from the remote repository.\n\n";

    std::cout << "git pull-request <source> <target> -m \"title\"\n";
    std::cout << "    Create a pull request.\n\n";

    std::cout << "git pull-request --list\n";
    std::cout << "    List pull requests.\n\n";

    std::cout << "git pull-request --reject <id>\n";
    std::cout << "    Reject a pull request.\n\n";

    std::cout << "git pull-request --accept <id>\n";
    std::cout << "    Accept a pull request.\n\n";

    std::cout << "===================================\n\n";
}


// --------------------------------------------------
// Status
// --------------------------------------------------


void CLI::showStatus() const {

    MyArrayList<WorkspaceFileStatus> files;

    if (!workspaceService.getChangedFiles(files)) {
        std::cout << "Error: Failed to scan workspace.\n";
        return;
    }

    MyArrayList<StagedFileStatus> stagedFiles;

    if (!stagingService.getStagedFiles(stagedFiles)) {
        std::cout << "Error: Failed to read staging area.\n";
        return;
    }

    // جدا کردن تغییرات Stage نشده
    MyArrayList<WorkspaceFileStatus> unstagedFiles;

    for (int i = 0; i < files.size(); i++) {

        WorkspaceFileStatus file = files.get(i);

        bool alreadyStaged = false;

        for (int j = 0; j < stagedFiles.size(); j++) {

            StagedFileStatus staged = stagedFiles.get(j);

            if (file.path != staged.path) {
                continue;
            }

            if (staged.changeType == ChangeType::DELETED &&
                file.changeType == WorkspaceChangeType::DELETED) {

                alreadyStaged = true;
                break;
            }

            if (staged.changeType != ChangeType::DELETED &&
                staged.contentHash == file.contentHash) {

                alreadyStaged = true;
                break;
            }
        }

        if (!alreadyStaged) {
            unstagedFiles.add(file);
        }
    }

    // نمایش Working Area
    std::cout << "\nChanges in Working Area:\n";

    if (unstagedFiles.size() == 0) {
        std::cout << "  No changes.\n";
    }

    for (int i = 0; i < unstagedFiles.size(); i++) {

        WorkspaceFileStatus file = unstagedFiles.get(i);

        std::cout << "  ";

        switch (file.changeType) {

        case WorkspaceChangeType::UNTRACKED:
            std::cout << "[UNTRACKED] ";
            break;

        case WorkspaceChangeType::MODIFIED:
            std::cout << "[MODIFIED]  ";
            break;

        case WorkspaceChangeType::DELETED:
            std::cout << "[DELETED]   ";
            break;
        }

        std::cout << file.path << "\n";
    }

    // نمایش Staging Area
    std::cout << "\nChanges in Staging Area:\n";

    if (stagedFiles.size() == 0) {
        std::cout << "  No staged changes.\n";
    }

    for (int i = 0; i < stagedFiles.size(); i++) {

        StagedFileStatus file = stagedFiles.get(i);

        std::cout << "  ";

        switch (file.changeType) {

        case ChangeType::ADDED:
            std::cout << "[ADDED]     ";
            break;

        case ChangeType::MODIFIED:
            std::cout << "[MODIFIED]  ";
            break;

        case ChangeType::DELETED:
            std::cout << "[DELETED]   ";
            break;
        }

        std::cout << file.path << "\n";
    }

    std::cout << "\n";
}



// --------------------------------------------------
// Execute Command
// --------------------------------------------------

bool CLI::executeCommand(
    const std::string& command
) {

    std::string tokens[8];
    int tokenCount = 0;

    if (!tokenize(
        command,
        tokens,
        8,
        tokenCount
    )) {

        std::cout << "Error: Invalid command syntax.\n";
        return true;
    }

    if (tokenCount == 0) {
        return true;
    }

    // دستور help
    if (tokens[0] == "help") {

        if (tokenCount != 1) {
            std::cout << "Error: Invalid help command.\n";
            return true;
        }

        showHelp();
        return true;
    }

    // دستور exit
    if (tokens[0] == "exit") {

        if (tokenCount != 1) {
            std::cout << "Error: Invalid exit command.\n";
            return true;
        }

        return false;
    }

    if (tokens[0] != "git") {

        std::cout << "Error: Unknown command.\n";
        return true;
    }

    if (tokenCount < 2) {

        std::cout << "Error: Incomplete git command.\n";
        return true;
    }

    // دستور git init
    if (tokens[1] == "init") {

        if (tokenCount != 2) {
            std::cout << "Usage: git init\n";
            return true;
        }

        if (repositoryReady) {
            std::cout << "Error: Repository already initialized.\n";
            return true;
        }

        if (repositoryService.initialize("main")) {

            repositoryReady = true;

            std::cout
                << "Initialized empty repository on branch main.\n";
        }
        else {
            std::cout << "Error: Repository initialization failed.\n";
        }

        return true;
    }

    // دستور git clone حتی خارج از یک مخزن هم قابل اجراست.
    if (tokens[1] == "clone") {
        if (tokenCount != 4) {
            std::cout << "Usage: git clone <remote_path> <local_path>\n";
            return true;
        }

        if (remoteService.cloneRepository(tokens[2], tokens[3])) {
            repositoryReady = true;
            std::cout << "Repository cloned successfully.\n";
            std::cout << "Current repository: " << tokens[3] << "\n";
        }
        else {
            std::cout << "Error: Clone failed. Check the source repository "
                << "and make sure the destination is empty.\n";
        }

        return true;
    }

    if (!repositoryReady) {

        std::cout
            << "Error: Repository is not initialized. "
            << "Run 'git init' first.\n";

        return true;
    }

    // دستور git remote
    if (tokens[1] == "remote") {

        if (tokenCount != 3) {
            std::cout << "Usage: git remote <remote_path>\n";
            return true;
        }

        if (remoteService.setRemote(tokens[2])) {
            std::cout << "Remote path saved successfully.\n";
        }
        else {
            std::cout << "Error: Failed to save remote path.\n";
        }

        return true;
    }

    // دستور git push
    if (tokens[1] == "push") {
        if (tokenCount != 3) {
            std::cout << "Usage: git push <branch_name>\n";
            return true;
        }

        if (remoteService.push(tokens[2])) {
            std::cout << "Push completed successfully.\n";
        }
        else {
            std::cout << "Error: Push failed. Check the remote path, branch, "
                << "and remote history.\n";
        }
        return true;
    }

    // دستور git pull
    if (tokens[1] == "pull") {
        if (tokenCount != 3) {
            std::cout << "Usage: git pull <branch_name>\n";
            return true;
        }

        if (remoteService.pull(tokens[2])) {
            std::cout << "Pull completed successfully.\n";
        }
        else {
            std::cout << "Error: Pull failed. Check the remote branch and make sure "
                << "the Working Area and Staging are clean and there are no local commits to push.\n";
        }
        return true;
    }

    // دستورهای Pull Request
    if (tokens[1] == "pull-request") {

        if (tokenCount == 3 && tokens[2] == "--list") {
            if (!pullRequestService.list()) {
                std::cout << "Error: Failed to list pull requests.\n";
            }
            return true;
        }

        if (tokenCount == 4 && tokens[2] == "--reject") {
            try {
                int id = std::stoi(tokens[3]);
                if (pullRequestService.reject(id)) {
                    std::cout << "Pull request rejected successfully.\n";
                }
                else {
                    std::cout << "Error: Failed to reject pull request.\n";
                }
            }
            catch (const std::exception&) {
                std::cout << "Error: Invalid pull request ID.\n";
            }
            return true;
        }

        if (tokenCount == 4 && tokens[2] == "--accept") {
            try {
                int id = std::stoi(tokens[3]);
                if (pullRequestService.accept(id)) {
                    std::cout << "Pull request accepted successfully.\n";
                }
                else {
                    std::cout << "Error: Failed to accept pull request.\n";
                }
            }
            catch (const std::exception&) {
                std::cout << "Error: Invalid pull request ID.\n";
            }
            return true;
        }

        if (tokenCount == 6 && tokens[4] == "-m") {
            if (pullRequestService.create(tokens[2], tokens[3], tokens[5])) {
                std::cout << "Pull request created successfully.\n";
            }
            else {
                std::cout << "Error: Failed to create pull request.\n";
            }
            return true;
        }

        std::cout
            << "Usage: git pull-request <source> <target> -m \"title\"\n"
            << "   or: git pull-request --list\n"
            << "   or: git pull-request --reject <id>\n"
            << "   or: git pull-request --accept <id>\n";
        return true;
    }

    // در حالت Detached HEAD فقط مشاهده وضعیت و تاریخچه مجاز است.
    if (branchService.isDetachedHead() &&
        (tokens[1] == "add" || tokens[1] == "rm" ||
         tokens[1] == "commit" || tokens[1] == "restore")) {
        std::cout << "Error: This command is not allowed in Detached HEAD.\n";
        return true;
    }

    // دستور git register
    if (tokens[1] == "register") {

        if (tokenCount != 4) {
            std::cout
                << "Usage: git register <name> <email>\n";
            return true;
        }

        if (configService.registerUser(tokens[2], tokens[3])) {
            std::cout << "Author successfully registered.\n";
        }
        else {
            std::cout << "Error: Registration failed.\n";
        }

        return true;
    }

    // دستور git status
    if (tokens[1] == "status") {

        if (tokenCount != 2) {
            std::cout << "Usage: git status\n";
            return true;
        }

        showStatus();
        return true;
    }

    // دستور git add
    if (tokens[1] == "add") {

        if (tokenCount != 3) {
            std::cout << "Usage: git add <file> OR git add .\n";
            return true;
        }

        bool success = false;

        if (tokens[2] == ".") {
            success = stagingService.addAll();
        }
        else {
            success = stagingService.addFile(tokens[2]);
        }

        if (success) {
            std::cout << "Changes successfully staged.\n";
        }
        else {
            std::cout << "Error: Failed to stage changes.\n";
        }

        return true;
    }

    // دستور git rm
    if (tokens[1] == "rm") {

        if (tokenCount != 3) {
            std::cout << "Usage: git rm <file>\n";
            return true;
        }

        if (stagingService.removeTrackedFile(tokens[2])) {
            std::cout << "File removed successfully.\n";
        }
        else {
            std::cout << "Error: Failed to remove file.\n";
        }

        return true;
    }

    // دستور git ls-files
    if (tokens[1] == "ls-files") {

        if (tokenCount != 2) {
            std::cout << "Usage: git ls-files\n";
            return true;
        }

        MyArrayList<std::string> files;

        if (!stagingService.getTrackedFiles(files)) {
            std::cout << "Error: Failed to retrieve tracked files.\n";
            return true;
        }

        std::cout << "\nTracked files:\n";

        if (files.size() == 0) {
            std::cout << "  No tracked files.\n";
        }

        for (int i = 0; i < files.size(); i++) {
            std::cout << "  " << files.get(i) << "\n";
        }

        std::cout << "\n";

        return true;
    }

    // دستور git commit
    if (tokens[1] == "commit") {

        if (tokenCount != 4 || tokens[2] != "-m") {
            std::cout << "Usage: git commit -m \"message\"\n";
            return true;
        }

        if (!configService.hasRegisteredUser()) {
            std::cout << "Error: Register author information first.\n";
            return true;
        }

        std::string commitId;

        if (commitService.createCommit(
            tokens[3],
            configService.getAuthorName(),
            configService.getAuthorEmail(),
            commitId
        )) {

            std::cout
                << "Commit created successfully.\n"
                << "Commit ID: " << commitId << "\n";
        }
        else {
            std::cout << "Error: Commit creation failed.\n";
        }

        return true;
    }

    // دستور git restore
    if (tokens[1] == "restore") {

        if (tokenCount == 4 && tokens[2] == "--staged") {

            if (restoreService.restoreStagedFile(tokens[3])) {
                std::cout << "File removed from staging successfully.\n";
            }
            else {
                std::cout << "Error: Failed to restore staged file.\n";
            }

            return true;
        }

        if (tokenCount == 3) {

            if (restoreService.restoreFile(tokens[2])) {
                std::cout << "File restored successfully.\n";
            }
            else {
                std::cout << "Error: File restoration failed.\n";
            }

            return true;
        }

        std::cout
            << "Usage: git restore <file>\n"
            << "   or: git restore --staged <file>\n";

        return true;
    }

    // دستور git branch
    if (tokens[1] == "branch") {
        if (tokenCount == 2) {
            MyArrayList<std::string> branches;
            if (!branchService.getBranches(branches)) {
                std::cout << "Error: Failed to list branches.\n";
                return true;
            }

            std::cout << "\nBranches:\n";
            for (int i = 0; i < branches.size(); i++) {
                std::string name = branches.get(i);
                if (!branchService.isDetachedHead() &&
                    name == branchService.getCurrentBranchName()) {
                    std::cout << "* ";
                }
                else {
                    std::cout << "  ";
                }
                std::cout << name << "\n";
            }
            if (branchService.isDetachedHead()) {
                std::cout << "(HEAD detached)\n";
            }
            std::cout << "\n";
            return true;
        }

        if (tokenCount == 3) {
            if (branchService.createBranch(tokens[2])) {
                std::cout << "Branch created successfully.\n";
            }
            else {
                std::cout << "Error: Branch creation failed.\n";
            }
            return true;
        }

        std::cout << "Usage: git branch [branch_name]\n";
        return true;
    }

    // دستور git checkout
    if (tokens[1] == "checkout") {
        if (tokenCount != 3) {
            std::cout << "Usage: git checkout <branch_name|commit_id>\n";
            return true;
        }

        bool success = false;
        success = branchService.checkoutBranch(tokens[2]);
        if (!success) {
            success = branchService.checkoutCommit(tokens[2]);
        }

        if (success) {
            std::cout << "Checkout completed successfully.\n";
        }
        else {
            std::cout << "Error: Checkout failed. Check workspace and staging status.\n";
        }
        return true;
    }

    // دستور git log
    if (tokens[1] == "log") {

        if (tokenCount != 2) {
            std::cout << "Usage: git log\n";
            return true;
        }

        if (!historyService.showLog(std::cout)) {
            std::cout << "Error: Failed to display commit history.\n";
        }

        return true;
    }

    // دستور git show
    if (tokens[1] == "show") {

        if (tokenCount != 3) {
            std::cout << "Usage: git show <commitId>\n";
            return true;
        }

        historyService.showCommit(tokens[2], std::cout);

        return true;
    }

    // دستور git search
    if (tokens[1] == "search") {

        if (tokenCount != 3) {
            std::cout << "Usage: git search \"keyword\"\n";
            return true;
        }

        historyService.searchCommits(tokens[2], std::cout);

        return true;
    }

    // دستور git merge
    if (tokens[1] == "merge") {

        if (tokenCount == 3 && tokens[2] == "--abort") {
            mergeService.abortMerge(std::cout);
            return true;
        }

        if (tokenCount != 3) {
            std::cout << "Usage: git merge <branch>\n"
                << "   or: git merge --abort\n";
            return true;
        }

        if (!configService.hasRegisteredUser()) {
            std::cout << "Error: Register author information first.\n";
            return true;
        }

        mergeService.merge(tokens[2], std::cout);
        return true;
    }

    // دستور استاندارد رفع تعارض
    if (tokens[1] == "conflict") {
        if (tokenCount != 6 || tokens[2] != "resolve" || tokens[4] != "--use") {
            std::cout << "Usage: git conflict resolve <file> --use <ours|theirs|manual>\n";
            return true;
        }
        mergeService.resolveConflict(tokens[3], tokens[5], std::cout);
        return true;
    }

    // دستور git revert
    if (tokens[1] == "revert") {
        if (tokenCount != 3) {
            std::cout << "Usage: git revert <commitId>\n";
            return true;
        }
        std::string newCommitId;
        if (revertService.revert(tokens[2], newCommitId)) {
            std::cout << "Revert completed. New commit: " << newCommitId << "\n";
        }
        return true;
    }

    std::cout
        << "Error: Unknown git command. "
        << "Type 'help' for available commands.\n";

    return true;
}


// --------------------------------------------------
// Run
// --------------------------------------------------

void CLI::run() {

    repositoryReady = repositoryService.load();

    configService.loadConfig();

    if (repositoryReady) {
        if (!mergeService.restorePendingMerge(std::cout)) {
            std::cout << "Warning: Failed to restore pending merge.\n";
        }
    }

    std::cout << "\n";
    std::cout << "===================================\n";
    std::cout << "       Welcome to MyGit CLI        \n";
    std::cout << "===================================\n";

    std::cout
        << "Type 'help' to see available commands.\n";

    std::string command;

    while (true) {

        std::cout << "\nmygit> ";

        if (!std::getline(std::cin, command)) {
            break;
        }

        try {
            if (!executeCommand(command)) {
                break;
            }
        }
        catch (const VcsException& error) {
            std::cout << "MyGit error: " << error.what() << "\n";
        }
        catch (const std::exception& error) {
            std::cout << "Unexpected operation error: " << error.what() << "\n";
        }
        catch (...) {
            std::cout << "Unknown error occurred. The program is still running.\n";
        }
    }

    std::cout << "\nExiting MyGit CLI...\n";
}
