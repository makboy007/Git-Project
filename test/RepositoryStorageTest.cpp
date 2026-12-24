
#include "../Storage/RepositoryStorage.h"

#include <iostream>
#include <string>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

int passed = 0;
int failed = 0;

void test(const string& name, bool result) {
    if (result) {
        cout << "[PASS] " << name << '\n';
        passed++;
    }
    else {
        cout << "[FAIL] " << name << '\n';
        failed++;
    }
}

int main() {

    cout << "===== RepositoryStorage Recovery Tests =====\n\n";

    const string testRoot = "RepositoryRecoveryTest";

    // پاک کردن اجرای قبلی
    if (fs::exists(testRoot)) {
        fs::remove_all(testRoot);
    }

    fs::create_directories(testRoot);

    RepositoryStorage storage(testRoot);

    // --------------------------------------------------
    // 1. Initialize
    // --------------------------------------------------

    test(
        "Initialize repository",
        storage.initialize("main")
    );

    test(
        "Repository should be initialized",
        storage.isInitialized()
    );

    // --------------------------------------------------
    // 2. Load Current Branch
    // --------------------------------------------------

    string currentBranch;

    test(
        "Load current branch",
        storage.loadCurrentBranch(currentBranch)
    );

    test(
        "Current branch should be main",
        currentBranch == "main"
    );

    // --------------------------------------------------
    // 3. Root Branch
    // --------------------------------------------------

    string head;
    string parent;
    string fork;

    test(
        "Load root branch",
        storage.loadBranch("main", head, parent, fork)
    );

    test(
        "Root branch should have empty HEAD",
        head.empty()
    );

    test(
        "Root branch should have no parent",
        parent.empty()
    );

    test(
        "Root branch should have no fork commit",
        fork.empty()
    );

    // --------------------------------------------------
    // 4. Save Child Branch
    // --------------------------------------------------

    test(
        "Save feature branch",
        storage.saveBranch(
            "feature",
            "commit_002",
            "main",
            "commit_001"
        )
    );

    // --------------------------------------------------
    // 5. Load Child Branch
    // --------------------------------------------------

    test(
        "Load feature branch",
        storage.loadBranch("feature", head, parent, fork)
    );

    test(
        "Feature HEAD should be correct",
        head == "commit_002"
    );

    test(
        "Feature parent should be main",
        parent == "main"
    );

    test(
        "Feature fork commit should be correct",
        fork == "commit_001"
    );

    // --------------------------------------------------
    // 6. Update Branch HEAD
    // --------------------------------------------------

    test(
        "Update feature HEAD",
        storage.updateBranchHead("feature", "commit_003")
    );

    test(
        "Load feature after HEAD update",
        storage.loadBranch("feature", head, parent, fork)
    );

    test(
        "Updated HEAD should be correct",
        head == "commit_003"
    );

    test(
        "Parent should remain unchanged",
        parent == "main"
    );

    test(
        "Fork commit should remain unchanged",
        fork == "commit_001"
    );

    // --------------------------------------------------
    // 7. Branch Count
    // --------------------------------------------------

    test(
        "Branch count should be 2",
        storage.getBranchCount() == 2
    );

    // --------------------------------------------------
    // 8. Branch Names
    // --------------------------------------------------

    string branchNames[2];

    bool namesLoaded =
        storage.getBranchNames(branchNames, 2);

    test(
        "Load branch names",
        namesLoaded
    );

    bool hasMain = false;
    bool hasFeature = false;

    for (int i = 0; i < 2; i++) {
        if (branchNames[i] == "main") {
            hasMain = true;
        }

        if (branchNames[i] == "feature") {
            hasFeature = true;
        }
    }

    test(
        "Branch names should contain main and feature",
        hasMain && hasFeature
    );

    // --------------------------------------------------
    // 9. Invalid Inputs
    // --------------------------------------------------

    test(
        "Reject invalid branch name",
        !storage.saveBranch("../invalid", "", "", "")
    );

    test(
        "Reject incomplete parent information",
        !storage.saveBranch(
            "invalid",
            "",
            "main",
            ""
        )
    );

    test(
        "Reject insufficient branch array capacity",
        !storage.getBranchNames(branchNames, 1)
    );

    // --------------------------------------------------
    // 10. Commit Count
    // --------------------------------------------------

    test(
        "Initial commit count should be zero",
        storage.getCommitCount() == 0
    );

    cout << "\n===== Test Summary =====\n";
    cout << "Passed: " << passed << '\n';
    cout << "Failed: " << failed << '\n';

    fs::remove_all(testRoot);

    return failed == 0 ? 0 : 1;
}
