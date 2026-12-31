
#include "MergeService.h"

#include <sstream>
#include <iostream>


// --------------------------------------------------
// Constructor
// --------------------------------------------------

MergeService::MergeService(
    Repository& repository,
    RepositoryService& repositoryService,
    WorkspaceService& workspaceService,
    StagingService& stagingService,
    CommitService& commitService,
    RestoreService& restoreService,
    ConfigService& configService
)
    : repository(repository),
    repositoryService(repositoryService),
    workspaceService(workspaceService),
    stagingService(stagingService),
    commitService(commitService),
    restoreService(restoreService),
    configService(configService) {
}


// --------------------------------------------------
// Get File Content From Commit
// --------------------------------------------------

bool MergeService::getFileContent(
    const Commit* commit,
    const std::string& path,
    bool& exists,
    std::string& content
) const {

    exists = false;
    content.clear();

    if (commit == nullptr) {
        return true;
    }

    TrackedFile trackedFile;

    if (!commit->getFile(path, trackedFile)) {
        return true;
    }

    exists = true;

    std::string physicalCommitId =
        trackedFile.getSourceCommitId();

    if (physicalCommitId.empty()) {
        physicalCommitId = commit->getId();
    }

    if (!repositoryService.loadFileContent(
        physicalCommitId,
        path,
        content
    )) {
        exists = false;
        content.clear();
        return false;
    }

    return true;
}


// --------------------------------------------------
// Add Unique Path
// --------------------------------------------------

void MergeService::addUniquePath(
    MyArrayList<std::string>& paths,
    const std::string& path
) const {

    if (!paths.contains(path)) {
        paths.add(path);
    }
}


// --------------------------------------------------
// Collect Commit Paths
// --------------------------------------------------

void MergeService::collectCommitPaths(
    const Commit* commit,
    MyArrayList<std::string>& paths
) const {

    if (commit == nullptr) {
        return;
    }

    int count = commit->getFileCount();

    if (count <= 0) {
        return;
    }

    std::string* filePaths =
        new std::string[count];

    commit->getFiles().copyInOrder(
        filePaths,
        nullptr
    );

    for (int i = 0; i < count; i++) {

        addUniquePath(
            paths,
            filePaths[i]
        );
    }

    delete[] filePaths;
}


// --------------------------------------------------
// Apply File Result
// --------------------------------------------------

bool MergeService::applyFileResult(
    const std::string& path,
    bool exists,
    const std::string& content
) {

    if (exists) {

        if (!workspaceService.writeFileContent(
            path,
            content
        )) {
            return false;
        }

        return stagingService.addFile(path);
    }

    if (!workspaceService.deleteWorkspaceFile(path)) {
        return false;
    }

    Commit* currentCommit =
        repository.getCurrentCommit();

    if (currentCommit != nullptr &&
        currentCommit->hasFile(path)) {

        return stagingService.stageDeletedFile(path);
    }

    return stagingService.removeFile(path);
}


// --------------------------------------------------
// Save Current Merge State
// --------------------------------------------------

bool MergeService::saveCurrentMergeState() const {

    std::string content;

    if (!mergeState.serialize(content)) {
        return false;
    }

    if (content.empty()) {
        return false;
    }

    return repositoryService.saveMergeState(content);
}


// --------------------------------------------------
// Restore Target State
// --------------------------------------------------

bool MergeService::restoreTargetState() {

    Commit* targetCommit =
        repository.getCommit(
            mergeState.getTargetCommitId()
        );

    if (targetCommit == nullptr) {
        return false;
    }

    if (!restoreService.checkoutCommitFiles(targetCommit)) {
        return false;
    }

    stagingService.clearStaging();

    return true;
}


// --------------------------------------------------
// Check Conflict Markers
// --------------------------------------------------

bool MergeService::containsConflictMarkers(
    const std::string& content
) const {

    if (content.find("<<<<<<< ours") != std::string::npos) {
        return true;
    }

    if (content.find("=======") != std::string::npos) {
        return true;
    }

    if (content.find(">>>>>>> theirs") != std::string::npos) {
        return true;
    }

    return false;
}


// --------------------------------------------------
// Merge
// --------------------------------------------------

bool MergeService::merge(
    const std::string& sourceBranch,
    std::ostream& output
) {

    // 1. Validate Merge Conditions

    if (sourceBranch.empty()) {
        output << "Source branch cannot be empty." << std::endl;
        return false;
    }

    if (repository.isDetachedHead()) {
        output << "Merge is not allowed in Detached HEAD."
            << std::endl;
        return false;
    }

    if (repository.getCurrentBranchName().empty()) {
        output << "No current branch." << std::endl;
        return false;
    }

    if (!repository.hasBranch(sourceBranch)) {
        output << "Source branch not found." << std::endl;
        return false;
    }

    std::string targetBranch =
        repository.getCurrentBranchName();

    if (sourceBranch == targetBranch) {
        output << "Cannot merge a branch into itself."
            << std::endl;
        return false;
    }

    if (mergeState.isActive() ||
        repositoryService.hasActiveMerge()) {

        output << "Another merge is already active."
            << std::endl;
        return false;
    }

    if (stagingService.hasStagedChanges()) {
        output << "Staging Area is not clean."
            << std::endl;
        return false;
    }

    MyArrayList<WorkspaceFileStatus> changedFiles;

    if (!workspaceService.scanWorkspace(changedFiles)) {
        output << "Cannot scan Workspace." << std::endl;
        return false;
    }

    if (changedFiles.size() != 0) {
        output << "Workspace is not clean."
            << std::endl;
        return false;
    }


    // 2. Get Branch Heads

    Commit* targetCommit =
        repository.getHeadCommit(targetBranch);

    Commit* sourceCommit =
        repository.getHeadCommit(sourceBranch);

    if (targetCommit == nullptr ||
        sourceCommit == nullptr) {

        output << "Both branches must have a Commit."
            << std::endl;
        return false;
    }

    std::string targetCommitId =
        targetCommit->getId();

    std::string sourceCommitId =
        sourceCommit->getId();


    // 3. Find LCA

    LCA lca(repository);

    std::string baseCommitId;

    if (!lca.findLowestCommonAncestor(
        targetCommitId,
        sourceCommitId,
        baseCommitId
    )) {

        output << "Cannot find common ancestor."
            << std::endl;
        return false;
    }

    if (baseCommitId == sourceCommitId) {
        output << "Already up to date."
            << std::endl;
        return true;
    }

    Commit* baseCommit =
        repository.getCommit(baseCommitId);

    if (baseCommit == nullptr) {
        output << "Base Commit not found."
            << std::endl;
        return false;
    }


    // 4. Start Merge State

    if (!mergeState.startMerge(
        sourceBranch,
        targetBranch,
        baseCommitId,
        targetCommitId,
        sourceCommitId
    )) {

        output << "Cannot start merge."
            << std::endl;
        return false;
    }


    // 5. Collect All File Paths

    MyArrayList<std::string> paths;

    collectCommitPaths(baseCommit, paths);
    collectCommitPaths(targetCommit, paths);
    collectCommitPaths(sourceCommit, paths);

    DiffEngine diffEngine;


    // 6. Three-Way Comparison

    for (int i = 0; i < paths.size(); i++) {

        std::string path = paths.get(i);

        bool baseExists = false;
        bool oursExists = false;
        bool theirsExists = false;

        std::string baseContent;
        std::string oursContent;
        std::string theirsContent;

        if (!getFileContent(
            baseCommit,
            path,
            baseExists,
            baseContent
        ) ||
            !getFileContent(
                targetCommit,
                path,
                oursExists,
                oursContent
            ) ||
            !getFileContent(
                sourceCommit,
                path,
                theirsExists,
                theirsContent
            )) {

            restoreTargetState();
            repositoryService.clearMergeState();
            mergeState.clear();

            output << "Cannot read file: "
                << path << std::endl;

            return false;
        }


        DiffResult result = diffEngine.compare(
            baseContent,
            baseExists,
            oursContent,
            oursExists,
            theirsContent,
            theirsExists
        );


        // Conflict

        if (result.status == DiffStatus::Conflict) {

            Conflict conflict(
                path,
                oursContent,
                theirsContent,
                oursExists,
                theirsExists
            );

            if (!mergeState.addConflict(conflict)) {

                restoreTargetState();
                repositoryService.clearMergeState();
                mergeState.clear();

                return false;
            }

            std::string conflictContent;

            conflictContent += "<<<<<<< ours\n";

            if (oursExists) {

                conflictContent += oursContent;

                if (!oursContent.empty() &&
                    oursContent.back() != '\n') {

                    conflictContent += "\n";
                }
            }

            conflictContent += "=======\n";

            if (theirsExists) {

                conflictContent += theirsContent;

                if (!theirsContent.empty() &&
                    theirsContent.back() != '\n') {

                    conflictContent += "\n";
                }
            }

            conflictContent += ">>>>>>> theirs\n";

            if (!workspaceService.writeFileContent(
                path,
                conflictContent
            )) {

                restoreTargetState();
                repositoryService.clearMergeState();
                mergeState.clear();

                output << "Cannot write conflict file: "
                    << path << std::endl;

                return false;
            }

            continue;
        }


        // Apply Non-Conflict Result

        bool sameAsOurs =
            result.fileExists == oursExists &&
            (!result.fileExists ||
                result.mergedContent == oursContent);

        if (sameAsOurs) {
            continue;
        }

        if (!applyFileResult(
            path,
            result.fileExists,
            result.mergedContent
        )) {

            restoreTargetState();
            repositoryService.clearMergeState();
            mergeState.clear();

            output << "Cannot apply merge result: "
                << path << std::endl;

            return false;
        }
    }


    // 7. Handle Conflicts

    if (mergeState.getConflictCount() > 0) {

        if (!saveCurrentMergeState()) {

            restoreTargetState();
            repositoryService.clearMergeState();
            mergeState.clear();

            output << "Cannot save merge state."
                << std::endl;

            return false;
        }

        output << "Merge stopped because conflicts were found."
            << std::endl;

        output << "Conflicting files:" << std::endl;

        for (int i = 0; i < mergeState.getConflictCount(); i++) {

            output << "  "
                << mergeState.getConflict(i).getFilePath()
                << std::endl;
        }

        output << "Resolve conflicts using:"
            << std::endl;

        output << "git conflict resolve <file_path> --use "
            << "<ours|theirs|manual>" << std::endl;

        return true;
    }


    // 8. Finish Automatic Merge

    return finishMerge(output);
}


// --------------------------------------------------
// Finish Merge
// --------------------------------------------------

bool MergeService::finishMerge(
    std::ostream& output
) {

    if (!mergeState.isActive() ||
        mergeState.hasUnresolvedConflicts()) {

        return false;
    }

    if (!stagingService.hasStagedChanges()) {

        if (!repositoryService.clearMergeState()) {
            output << "Cannot clear merge state."
                << std::endl;
            return false;
        }

        mergeState.clear();

        output << "Merge completed. No new changes."
            << std::endl;

        return true;
    }

    std::string message =
        "Merge branch '" +
        mergeState.getSourceBranch() +
        "' into '" +
        mergeState.getTargetBranch() +
        "'";

    std::string commitId;

    if (!commitService.createCommit(
        message,
        configService.getAuthorName(),
        configService.getAuthorEmail(),
        commitId
    )) {

        output << "Cannot create merge commit."
            << std::endl;

        return false;
    }

    if (!repositoryService.clearMergeState()) {

        output << "Merge commit created, but merge state "
            << "could not be removed." << std::endl;

        return false;
    }

    mergeState.clear();

    output << "Merge completed successfully."
        << std::endl;

    output << "Commit: " << commitId << std::endl;

    return true;
}


// --------------------------------------------------
// Resolve Conflict
// --------------------------------------------------

bool MergeService::resolveConflict(
    const std::string& filePath,
    const std::string& strategy,
    std::ostream& output
) {

    if (!mergeState.isActive()) {
        output << "No active merge." << std::endl;
        return false;
    }

    if (filePath.empty()) {
        output << "File path cannot be empty."
            << std::endl;
        return false;
    }

    if (strategy != "ours" &&
        strategy != "theirs" &&
        strategy != "manual") {

        output << "Invalid conflict resolution strategy."
            << std::endl;
        return false;
    }


    // Find Conflict

    int conflictIndex = -1;

    Conflict conflict;

    for (int i = 0; i < mergeState.getConflictCount(); i++) {

        Conflict current =
            mergeState.getConflict(i);

        if (current.getFilePath() == filePath) {

            conflictIndex = i;
            conflict = current;

            break;
        }
    }

    if (conflictIndex == -1) {

        output << "File is not in conflict list."
            << std::endl;

        return false;
    }

    if (conflict.isResolved()) {

        output << "Conflict already resolved."
            << std::endl;

        return false;
    }


    // Ours / Theirs

    if (strategy == "ours" ||
        strategy == "theirs") {

        bool exists =
            strategy == "ours"
            ? conflict.getOursExists()
            : conflict.getTheirsExists();

        std::string content =
            strategy == "ours"
            ? conflict.getOursContent()
            : conflict.getTheirsContent();

        if (!applyFileResult(
            filePath,
            exists,
            content
        )) {

            output << "Cannot apply selected version."
                << std::endl;

            return false;
        }
    }


    // Manual

    else {

        // ابتدا محتوای فعلی فایل را Stage می‌کنیم.
        if (!stagingService.addFile(filePath)) {

            output << "Cannot stage manually resolved file."
                << std::endl;

            return false;
        }

        std::string content;

        if (!stagingService.readStagedFileContent(
            filePath,
            content
        )) {

            stagingService.removeFile(filePath);

            output << "Cannot read manually edited file."
                << std::endl;

            return false;
        }

        if (containsConflictMarkers(content)) {

            stagingService.removeFile(filePath);

            output << "Conflict markers still exist."
                << std::endl;

            return false;
        }
    }


    // Mark Conflict Resolved

    if (!mergeState.resolveConflict(filePath)) {

        output << "Cannot update conflict state."
            << std::endl;

        return false;
    }

    if (!saveCurrentMergeState()) {

        output << "Cannot save updated merge state."
            << std::endl;

        return false;
    }

    output << "Resolved: " << filePath << std::endl;


    // Finish When All Conflicts Are Resolved

    if (!mergeState.hasUnresolvedConflicts()) {

        output << "All conflicts resolved."
            << std::endl;

        return finishMerge(output);
    }

    return true;
}


// --------------------------------------------------
// Abort Merge
// --------------------------------------------------

bool MergeService::abortMerge(
    std::ostream& output
) {

    if (!mergeState.isActive()) {

        output << "No active merge."
            << std::endl;

        return false;
    }

    if (!restoreTargetState()) {

        output << "Cannot restore target branch state."
            << std::endl;

        return false;
    }

    if (!repositoryService.clearMergeState()) {

        output << "Cannot remove merge state file."
            << std::endl;

        return false;
    }

    mergeState.clear();

    output << "Merge aborted successfully."
        << std::endl;

    return true;
}


// --------------------------------------------------
// Restore Pending Merge
// --------------------------------------------------

bool MergeService::restorePendingMerge(
    std::ostream& output
) {

    if (!repositoryService.hasActiveMerge()) {

        mergeState.clear();

        return true;
    }

    std::string content;

    if (!repositoryService.loadMergeState(content)) {

        output << "Cannot load merge state."
            << std::endl;

        return false;
    }

    if (!mergeState.deserialize(content)) {

        output << "Merge state file is invalid."
            << std::endl;

        return false;
    }

    if (!mergeState.isActive() ||
        mergeState.getTargetBranch() !=
        repository.getCurrentBranchName()) {

        output << "Merge state does not match current branch."
            << std::endl;

        return false;
    }

    output << "Pending merge restored."
        << std::endl;

    if (mergeState.getConflictCount() > 0) {

        output << "Unresolved conflicts:"
            << std::endl;

        for (int i = 0; i < mergeState.getConflictCount(); i++) {

            Conflict conflict =
                mergeState.getConflict(i);

            if (!conflict.isResolved()) {

                output << "  "
                    << conflict.getFilePath()
                    << std::endl;
            }
        }
    }

    return true;
}


// --------------------------------------------------
// Has Active Merge
// --------------------------------------------------

bool MergeService::hasActiveMerge() const {

    return mergeState.isActive();
}
