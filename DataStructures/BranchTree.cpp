#include "BranchTree.h"

BranchTree::Node::Node(const string& name, const string& parentName,
                       const string& forkId) {
    branchName = name;
    parentBranchName = parentName;
    forkCommitId = forkId;
    firstChild = nullptr;
    nextSibling = nullptr;
}

BranchTree::BranchTree() {
    root = nullptr;
    currentSize = 0;
}

BranchTree::~BranchTree() {
    clear();
}

BranchTree::Node* BranchTree::searchHelper(
    Node* node, const string& branchName) const {

    if (node == nullptr) {
        return nullptr;
    }

    if (node->branchName == branchName) {
        return node;
    }

    Node* result = searchHelper(node->firstChild, branchName);

    if (result != nullptr) {
        return result;
    }

    return searchHelper(node->nextSibling, branchName);
}


bool BranchTree::hasCommitInBranchHistory(
    Node* branch, const string& commitId) const {

    if (branch == nullptr) {
        return false;
    }

    if (branch->commits.contains(commitId)) {
        return true;
    }

    if (branch->parentBranchName.empty()) {
        return false;
    }

    if (branch->forkCommitId == commitId) {
        return true;
    }

    Node* parent = searchHelper(root, branch->parentBranchName);
    return hasCommitUpTo(parent, commitId, branch->forkCommitId);
}

// بررسی می‌کند کامیت موردنظر حداکثر تا کامیت مشخص‌شده در تاریخچه باشد.
bool BranchTree::hasCommitUpTo(Node* branch, const string& commitId,
                               const string& lastCommitId) const {
    if (branch == nullptr) {
        return false;
    }

    int commitIndex = -1;
    int lastIndex = -1;

    // ابتدا جایگاه کامیت‌ها را در لیست اختصاصی همین شاخه پیدا می‌کنیم.
    for (int i = 0; i < branch->commits.size(); i++) {
        string currentCommit;
        branch->commits.get(i, currentCommit);

        if (currentCommit == commitId) {
            commitIndex = i;
        }

        if (currentCommit == lastCommitId) {
            lastIndex = i;
        }
    }

    // اگر کامیت مرزی در همین شاخه باشد، کامیت‌های اختصاصی بعد از آن مجاز نیستند.
    if (lastIndex != -1) {
        if (commitIndex != -1) {
            return commitIndex <= lastIndex;
        }

        // کامیت موردنظر در لیست اختصاصی نیست؛ تاریخچه قبل از انشعاب را بررسی می‌کنیم.
        if (branch->parentBranchName.empty()) {
            return false;
        }

        Node* parent = searchHelper(root, branch->parentBranchName);
        return hasCommitUpTo(parent, commitId, branch->forkCommitId);
    }

    // کامیت مرزی در لیست اختصاصی این شاخه نیست؛ باید در تاریخچه والد باشد.
    if (branch->parentBranchName.empty()) {
        return false;
    }

    Node* parent = searchHelper(root, branch->parentBranchName);
    if (parent == nullptr) {
        return false;
    }

    // ابتدا مطمئن می‌شویم کامیت مرزی واقعاً تا نقطه انشعاب در والد وجود دارد.
    if (!hasCommitUpTo(parent, lastCommitId, branch->forkCommitId)) {
        return false;
    }

    // سپس کامیت موردنظر را تا همان کامیت مرزی در تاریخچه والد بررسی می‌کنیم.
    return hasCommitUpTo(parent, commitId, lastCommitId);
}

// بررسی شناسه کامیت در تمام کامیت‌های اختصاصی درخت
bool BranchTree::containsCommitHelper(
    Node* node, const string& commitId) const {

    if (node == nullptr) {
        return false;
    }

    if (node->commits.contains(commitId)) {
        return true;
    }

    if (containsCommitHelper(node->firstChild, commitId)) {
        return true;
    }

    return containsCommitHelper(node->nextSibling, commitId);
}

bool BranchTree::createRoot(const string& branchName) {
    if (root != nullptr || branchName.empty()) {
        return false;
    }

    root = new Node(branchName, "", "");
    currentSize = 1;

    return true;
}

bool BranchTree::createBranch(const string& branchName,
                              const string& parentBranchName,
                              const string& forkCommitId) {
    if (branchName.empty() || parentBranchName.empty() ||
        forkCommitId.empty() || root == nullptr) {
        return false;
    }

    if (contains(branchName)) {
        return false;
    }

    Node* parent = searchHelper(root, parentBranchName);

    if (parent == nullptr) {
        return false;
    }

    // نقطه انشعاب باید در تاریخچه کامل شاخه والد وجود داشته باشد.
    if (!hasCommitInBranchHistory(parent, forkCommitId)) {
        return false;
    }

    Node* newNode = new Node(branchName, parentBranchName, forkCommitId);

    newNode->nextSibling = parent->firstChild;
    parent->firstChild = newNode;

    currentSize++;
    return true;
}

bool BranchTree::contains(const string& branchName) const {
    return searchHelper(root, branchName) != nullptr;
}

bool BranchTree::getParent(const string& branchName,
                           string& parentName) const {
    Node* node = searchHelper(root, branchName);

    if (node == nullptr) {
        return false;
    }

    parentName = node->parentBranchName;
    return true;
}

bool BranchTree::getForkCommitId(const string& branchName,
                                 string& forkCommitId) const {
    Node* node = searchHelper(root, branchName);

    if (node == nullptr) {
        return false;
    }

    forkCommitId = node->forkCommitId;
    return true;
}

bool BranchTree::addCommit(const string& branchName,
                           const string& commitId) {
    if (commitId.empty()) {
        return false;
    }

    Node* node = searchHelper(root, branchName);

    if (node == nullptr) {
        return false;
    }

    if (containsCommitHelper(root, commitId)) {
        return false;
    }

    node->commits.addLast(commitId);
    return true;
}

int BranchTree::getCommitCount(const string& branchName) const {
    Node* node = searchHelper(root, branchName);

    if (node == nullptr) {
        return -1;
    }

    return node->commits.size();
}

bool BranchTree::copyCommitHistory(const string& branchName,
                                   string* output,
                                   int outputCapacity) const {
    Node* node = searchHelper(root, branchName);

    if (node == nullptr || output == nullptr ||
        outputCapacity < node->commits.size()) {
        return false;
    }

    node->commits.copyReverse(output);
    return true;
}

void BranchTree::copyNamesHelper(Node* node, string* output,
                                 int& index) const {
    if (node == nullptr) {
        return;
    }

    output[index] = node->branchName;
    index++;

    copyNamesHelper(node->firstChild, output, index);
    copyNamesHelper(node->nextSibling, output, index);
}

void BranchTree::copyBranchNames(string* output) const {
    if (output == nullptr) {
        return;
    }

    int index = 0;
    copyNamesHelper(root, output, index);
}

int BranchTree::size() const {
    return currentSize;
}

bool BranchTree::isEmpty() const {
    return currentSize == 0;
}

void BranchTree::clearHelper(Node* node) {
    if (node == nullptr) {
        return;
    }

    clearHelper(node->firstChild);
    clearHelper(node->nextSibling);

    delete node;
}

void BranchTree::clear() {
    clearHelper(root);
    root = nullptr;
    currentSize = 0;
}
