
#include "LCA.h"
LCA::LCA(const Repository& repository)
    : repository(repository) {
}


// --------------------------------------------------
// Collect Ancestors
// --------------------------------------------------

bool LCA::collectAncestors(
    const string& commitId,
    MyHashMap<int>& ancestors
) const {

    int commitCount = repository.getCommitCount();

    if (commitCount <= 0) {
        return false;
    }

    // صف برای پیمایش کامیت‌ها
    string* queue = new string[commitCount];

    int front = 0;
    int rear = 0;

    queue[rear++] = commitId;

    ancestors.put(commitId, 0);

    while (front < rear) {

        string currentId = queue[front++];

        Commit* currentCommit = repository.getCommit(currentId);

        if (currentCommit == nullptr) {
            delete[] queue;
            return false;
        }

        int currentDistance = 0;
        ancestors.get(currentId, currentDistance);

        // بررسی والد اول
        string parentId = currentCommit->getParentCommitId();

        if (!parentId.empty()) {

            if (!repository.hasCommit(parentId)) {
                delete[] queue;
                return false;
            }

            if (!ancestors.containsKey(parentId)) {

                ancestors.put(parentId, currentDistance + 1);

                queue[rear++] = parentId;
            }
        }

        // بررسی والد دوم
        string secondParentId =
            currentCommit->getSecondParentCommitId();

        if (!secondParentId.empty()) {

            if (!repository.hasCommit(secondParentId)) {
                delete[] queue;
                return false;
            }

            if (!ancestors.containsKey(secondParentId)) {

                ancestors.put(
                    secondParentId,
                    currentDistance + 1
                );

                queue[rear++] = secondParentId;
            }
        }
    }

    delete[] queue;

    return true;
}


// --------------------------------------------------
// Find Lowest Common Ancestor
// --------------------------------------------------

bool LCA::findLowestCommonAncestor(
    const string& firstCommitId,
    const string& secondCommitId,
    string& result
) const {

    result.clear();

    // بررسی اعتبار کامیت‌ها
    if (firstCommitId.empty() ||
        secondCommitId.empty() ||
        !repository.hasCommit(firstCommitId) ||
        !repository.hasCommit(secondCommitId)) {

        return false;
    }

    // ذخیره تمام والدین کامیت اول
    MyHashMap<int> firstAncestors;

    if (!collectAncestors(firstCommitId, firstAncestors)) {
        return false;
    }

    int commitCount = repository.getCommitCount();

    // صف پیمایش والدین کامیت دوم
    string* queue = new string[commitCount];

    // نگهداری فاصله کامیت‌های بازدیدشده
    MyHashMap<int> secondAncestors;

    int front = 0;
    int rear = 0;

    queue[rear++] = secondCommitId;

    secondAncestors.put(secondCommitId, 0);

    bool found = false;

    int bestDistance = 0;

    while (front < rear) {

        string currentId = queue[front++];

        Commit* currentCommit = repository.getCommit(currentId);

        if (currentCommit == nullptr) {
            delete[] queue;
            return false;
        }

        int currentDistance = 0;
        secondAncestors.get(currentId, currentDistance);

        // بررسی مشترک بودن کامیت
        int firstDistance = 0;

        if (firstAncestors.get(currentId, firstDistance)) {

            int totalDistance =
                firstDistance + currentDistance;

            if (!found || totalDistance < bestDistance) {

                found = true;
                bestDistance = totalDistance;
                result = currentId;
            }
        }

        // بررسی والد اول
        string parentId = currentCommit->getParentCommitId();

        if (!parentId.empty()) {

            if (!repository.hasCommit(parentId)) {
                delete[] queue;
                result.clear();
                return false;
            }

            if (!secondAncestors.containsKey(parentId)) {

                secondAncestors.put(
                    parentId,
                    currentDistance + 1
                );

                queue[rear++] = parentId;
            }
        }

        // بررسی والد دوم
        string secondParentId =
            currentCommit->getSecondParentCommitId();

        if (!secondParentId.empty()) {

            if (!repository.hasCommit(secondParentId)) {
                delete[] queue;
                result.clear();
                return false;
            }

            if (!secondAncestors.containsKey(secondParentId)) {

                secondAncestors.put(
                    secondParentId,
                    currentDistance + 1
                );

                queue[rear++] = secondParentId;
            }
        }
    }

    delete[] queue;

    return found;
}
