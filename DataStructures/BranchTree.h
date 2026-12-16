#ifndef BRANCH_TREE_H
#define BRANCH_TREE_H

#include <string>
#include "MyLinkedList.h"

using namespace std;

class BranchTree {
private:
    struct Node {
        string branchName;
        string parentBranchName;
        string forkCommitId;
        MyLinkedList<string> commits;

        Node* firstChild;
        Node* nextSibling;

        Node(const string& name, const string& parentName,
             const string& forkId);
    };

    Node* root;
    int currentSize;

    Node* searchHelper(Node* node, const string& branchName) const;
    bool hasCommitInBranchHistory(Node* branch, const string& commitId) const;
    bool hasCommitUpTo(Node* branch, const string& commitId,
                        const string& lastCommitId) const;
    bool containsCommitHelper(Node* node, const string& commitId) const;
    void copyNamesHelper(Node* node, string* output, int& index) const;
    void clearHelper(Node* node);

public:
    BranchTree();
    ~BranchTree();

    BranchTree(const BranchTree& other) = delete;
    BranchTree& operator=(const BranchTree& other) = delete;

    bool createRoot(const string& branchName);
    bool createBranch(const string& branchName,
                      const string& parentBranchName,
                      const string& forkCommitId);

    bool contains(const string& branchName) const;

    bool getParent(const string& branchName, string& parentName) const;
    bool getForkCommitId(const string& branchName, string& forkCommitId) const;

    bool addCommit(const string& branchName, const string& commitId);

    int getCommitCount(const string& branchName) const;

    bool copyCommitHistory(const string& branchName, string* output,
                           int outputCapacity) const;

    void copyBranchNames(string* output) const;

    int size() const;
    bool isEmpty() const;
    void clear();
};

#endif
