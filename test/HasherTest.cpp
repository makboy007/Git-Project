
#include "../Algorithms/Hasher.h"

#include <iostream>
#include <string>

using namespace std;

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

    cout << "\n===== Hasher Tests =====\n\n";

    // ==================================================
    // Part 1: hashBlob Tests
    // ==================================================

    // 1. Empty Blob Hash
    string emptyHash = Hasher::hashBlob("");

    cout << "Actual Empty Hash: " << emptyHash << '\n';

    test(
        "Empty blob hash",
        emptyHash == "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391"
    );

    // 2. ABC Blob Hash
    string abcHash = Hasher::hashBlob("abc");

    cout << "Actual ABC Hash: " << abcHash << '\n';

    test(
        "ABC blob hash",
        abcHash == "f2ba8f84ab5c1bce84a7b441cb1959cfc7093b7f"
    );

    // 3. Hash Length
    string blobHash = Hasher::hashBlob("Hello World");

    test(
        "Hash should contain 40 characters",
        blobHash.length() == 40
    );

    // 4. Same Content
    test(
        "Same content should produce same hash",
        Hasher::hashBlob("MyGit") ==
        Hasher::hashBlob("MyGit")
    );

    // 5. Different Content
    test(
        "Different content should produce different hashes",
        Hasher::hashBlob("MyGit") !=
        Hasher::hashBlob("MyGit2")
    );

    // 6. Binary Data
    string binaryData;

    binaryData.push_back('\0');
    binaryData.push_back('A');
    binaryData.push_back('\0');
    binaryData.push_back('B');

    test(
        "Binary content should be hashed",
        Hasher::hashBlob(binaryData).length() == 40
    );

    // 7. Whitespace Sensitivity
    test(
        "Whitespace should affect hash",
        Hasher::hashBlob("Hello") !=
        Hasher::hashBlob("Hello ")
    );


    // ==================================================
    // Part 2: hashCommit Tests
    // ==================================================

    cout << "\n===== hashCommit Tests =====\n\n";

    // Test 1: Same Commit
    Commit commit1(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    Commit commit2(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    string commitHash1 = Hasher::hashCommit(commit1);
    string commitHash2 = Hasher::hashCommit(commit2);

    test(
        "Same commits should produce same hash",
        commitHash1 == commitHash2
    );

    // Test 2: Hash Length
    test(
        "Commit hash length should be 40",
        commitHash1.length() == 40
    );

    // Test 3: Different Message
    Commit commit3(
        "", "Updated commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    test(
        "Different message should produce different hash",
        Hasher::hashCommit(commit3) != commitHash1
    );

    // Test 4: Different Author
    Commit commit4(
        "", "Initial commit", "Reza", "ali@example.com",
        "", "", 1700000000
    );

    test(
        "Different author should produce different hash",
        Hasher::hashCommit(commit4) != commitHash1
    );

    // Test 5: Different Email
    Commit commit5(
        "", "Initial commit", "Ali", "reza@example.com",
        "", "", 1700000000
    );

    test(
        "Different email should produce different hash",
        Hasher::hashCommit(commit5) != commitHash1
    );

    // Test 6: Different Timestamp
    Commit commit6(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000001
    );

    test(
        "Different timestamp should produce different hash",
        Hasher::hashCommit(commit6) != commitHash1
    );

    // Test 7: Different Parent
    Commit commit7(
        "", "Initial commit", "Ali", "ali@example.com",
        "parent_123", "", 1700000000
    );

    test(
        "Different parent should produce different hash",
        Hasher::hashCommit(commit7) != commitHash1
    );

    // Test 8: Different Second Parent
    Commit commit8(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "parent_456", 1700000000
    );

    test(
        "Different second parent should produce different hash",
        Hasher::hashCommit(commit8) != commitHash1
    );

    // Test 9: Different Files
    Commit commit9(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    commit9.addFile(TrackedFile("main.cpp", "abc123", ""));

    test(
        "Different files should produce different hash",
        Hasher::hashCommit(commit9) != commitHash1
    );

    // Test 10: Same Files
    Commit commit10(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    Commit commit11(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    commit10.addFile(TrackedFile("main.cpp", "abc123", ""));
    commit11.addFile(TrackedFile("main.cpp", "abc123", ""));

    test(
        "Same files should produce same hash",
        Hasher::hashCommit(commit10) ==
        Hasher::hashCommit(commit11)
    );

    // Test 11: File Insertion Order
    Commit commit12(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    Commit commit13(
        "", "Initial commit", "Ali", "ali@example.com",
        "", "", 1700000000
    );

    commit12.addFile(TrackedFile("a.cpp", "hash_a", ""));
    commit12.addFile(TrackedFile("b.cpp", "hash_b", ""));

    commit13.addFile(TrackedFile("b.cpp", "hash_b", ""));
    commit13.addFile(TrackedFile("a.cpp", "hash_a", ""));

    test(
        "File insertion order should not affect hash",
        Hasher::hashCommit(commit12) ==
        Hasher::hashCommit(commit13)
    );


    // ==================================================
    // Final Results
    // ==================================================

    cout << "\n===== Final Test Results =====\n";

    cout << "Passed: " << passed << '\n';
    cout << "Failed: " << failed << '\n';
    cout << "Total : " << passed + failed << '\n';

    return failed == 0 ? 0 : 1;
}

