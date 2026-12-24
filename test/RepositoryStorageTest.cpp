#include "../Storage/RepositoryStorage.h"
#include "../Core/Commit.h"
#include "../Core/TrackedFile.h"
#include "../Storage/FileManager.h"
#include <iostream>
#include <filesystem>
#include <string>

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
    const string testPath = "RepositoryStorage_Test_Temp";

    // پاک‌سازی اجرای قبلی
    if (fs::exists(testPath)) {
        fs::remove_all(testPath);
    }

    RepositoryStorage storage(testPath);

    cout << "\n===== RepositoryStorage Tests =====\n\n";

    // 1. وضعیت اولیه
    test(
        "Repository should not be initialized initially",
        !storage.isInitialized()
    );

    // 2. مقدار نامعتبر برای نام شاخه
    test(
        "Initialize should reject empty branch name",
        !storage.initialize("")
    );

    test(
        "Initialize should reject invalid branch name",
        !storage.initialize("../main")
    );

    // 3. مقداردهی اولیه
    test(
        "Initialize repository",
        storage.initialize("main")
    );

    test(
        "Repository should be initialized",
        storage.isInitialized()
    );

    // 4. بررسی ساختار پوشه‌ها و فایل‌ها
    string root = testPath + "/.mygit";

    test(
        "HEAD file should exist",
        FileManager::isFile(root + "/HEAD")
    );

    test(
        "config file should exist",
        FileManager::isFile(root + "/config")
    );

    test(
        "MERGE_STATE file should exist",
        FileManager::isFile(root + "/MERGE_STATE")
    );

    test(
        "commits directory should exist",
        FileManager::isDirectory(root + "/commits")
    );

    test(
        "staging directory should exist",
        FileManager::isDirectory(root + "/staging")
    );

    test(
        "refs/heads directory should exist",
        FileManager::isDirectory(root + "/refs/heads")
    );

    test(
        "pull-requests directory should exist",
        FileManager::isDirectory(root + "/pull-requests")
    );

    // 5. بررسی محتوای HEAD
    string content;

    bool headRead = FileManager::readFile(
        root + "/HEAD",
        content
    );

    test(
        "HEAD should contain initial branch reference",
        headRead && content == "ref: refs/heads/main"
    );

    // 6. جلوگیری از مقداردهی اولیه مجدد
    test(
        "Initialize should reject existing repository",
        !storage.initialize("develop")
    );

    // 7. ساخت یک Commit آزمایشی
    Commit commit(
        "commit001",
        "First commit",
        "Test User",
        "test@example.com",
        "",
        "",
        1700000000
    );

    commit.addFile(
        TrackedFile(
            "main.cpp",
            "hash001",
            "commit001"
        )
    );

    commit.addFile(
        TrackedFile(
            "README.md",
            "hash002",
            "commit001"
        )
    );

    // 8. ذخیره Commit
    test(
        "Save commit",
        storage.saveCommit(commit)
    );

    test(
        "Commit metadata file should exist",
        FileManager::isFile(
            root + "/commits/commit001/metadata"
        )
    );

    test(
        "Commit files directory should exist",
        FileManager::isDirectory(
            root + "/commits/commit001/files"
        )
    );

    test(
        "Commit should exist",
        storage.commitExists("commit001")
    );

    // 9. جلوگیری از ذخیره Commit تکراری
    test(
        "Saving duplicate commit should fail",
        !storage.saveCommit(commit)
    );

    // 10. بارگذاری Commit
    Commit* loadedCommit = nullptr;

    bool loaded = storage.loadCommit(
        "commit001",
        loadedCommit
    );

    test(
        "Load commit",
        loaded && loadedCommit != nullptr
    );

    if (loadedCommit != nullptr) {
        test(
            "Loaded commit ID should match",
            loadedCommit->getId() == "commit001"
        );

        test(
            "Loaded commit message should match",
            loadedCommit->getMessage() == "First commit"
        );

        test(
            "Loaded author name should match",
            loadedCommit->getAuthorName() == "Test User"
        );

        test(
            "Loaded author email should match",
            loadedCommit->getAuthorEmail() == "test@example.com"
        );

        test(
            "Loaded timestamp should match",
            loadedCommit->getTimestamp() == 1700000000
        );

        test(
            "Loaded commit should have two files",
            loadedCommit->getFileCount() == 2
        );

        TrackedFile file;

        bool foundMain = loadedCommit->getFile(
            "main.cpp",
            file
        );

        test(
            "Loaded main.cpp should exist",
            foundMain
        );

        if (foundMain) {
            test(
                "main.cpp hash should match",
                file.getContentHash() == "hash001"
            );

            test(
                "main.cpp source commit should match",
                file.getSourceCommitId() == "commit001"
            );
        }

        bool foundReadme = loadedCommit->getFile(
            "README.md",
            file
        );

        test(
            "Loaded README.md should exist",
            foundReadme
        );

        if (foundReadme) {
            test(
                "README.md hash should match",
                file.getContentHash() == "hash002"
            );
        }

        delete loadedCommit;
        loadedCommit = nullptr;
    }

    // 11. بارگذاری Commit ناموجود
    loadedCommit = nullptr;

    test(
        "Loading nonexistent commit should fail",
        !storage.loadCommit("missing001", loadedCommit)
        && loadedCommit == nullptr
    );

    // 12. شناسه نامعتبر
    test(
        "Invalid commit ID should not exist",
        !storage.commitExists("../commit001")
    );

    test(
        "Loading invalid commit ID should fail",
        !storage.loadCommit("../commit001", loadedCommit)
        && loadedCommit == nullptr
    );

    // 13. تغییر HEAD شاخه
    test(
        "Update main branch head",
        storage.updateBranchHead("main", "commit001")
    );

    string branchContent;

    bool branchRead = FileManager::readFile(
        root + "/refs/heads/main",
        branchContent
    );

    test(
        "Branch head should contain commit ID",
        branchRead && branchContent == "commit001"
    );

    // 14. تغییر HEAD به مقدار خالی
    test(
        "Update branch head to empty",
        storage.updateBranchHead("main", "")
    );

    branchContent.clear();

    branchRead = FileManager::readFile(
        root + "/refs/heads/main",
        branchContent
    );

    test(
        "Branch head should become empty",
        branchRead && branchContent.empty()
    );

    // 15. نام شاخه نامعتبر یا ناموجود
    test(
        "Update invalid branch should fail",
        !storage.updateBranchHead("../main", "commit001")
    );

    test(
        "Update nonexistent branch should fail",
        !storage.updateBranchHead("develop", "commit001")
    );

    test(
        "Update with invalid commit ID should fail",
        !storage.updateBranchHead("main", "../commit")
    );

    // 16. ذخیره Commit بدون فایل
    Commit emptyCommit(
        "empty001",
        "Empty commit",
        "Test User",
        "test@example.com"
    );

    test(
        "Save empty commit",
        storage.saveCommit(emptyCommit)
    );

    loadedCommit = nullptr;

    bool emptyLoaded = storage.loadCommit(
        "empty001",
        loadedCommit
    );

    test(
        "Load empty commit",
        emptyLoaded && loadedCommit != nullptr
    );

    if (loadedCommit != nullptr) {
        test(
            "Empty commit should have zero files",
            loadedCommit->getFileCount() == 0
        );

        delete loadedCommit;
    }

    // نتیجه
    cout << "\n===== Test Results =====\n";
    cout << "Passed: " << passed << '\n';
    cout << "Failed: " << failed << '\n';
    cout << "Total : " << passed + failed << '\n';

    // پاک‌سازی
    if (fs::exists(testPath)) {
        fs::remove_all(testPath);
    }

    return failed == 0 ? 0 : 1;
}