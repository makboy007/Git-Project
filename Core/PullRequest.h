
#ifndef PULL_REQUEST_H
#define PULL_REQUEST_H

#include <string>

using namespace std;

class PullRequest {
private:
    int id;
    string title;
    string sourceBranch;
    string targetBranch;
    string status;

public:
    PullRequest(
        int id,
        const string& title,
        const string& sourceBranch,
        const string& targetBranch,
        const string& status = "OPEN"
    );

    int getId() const;

    const string& getTitle() const;

    const string& getSourceBranch() const;

    const string& getTargetBranch() const;

    const string& getStatus() const;

    void setStatus(const string& newStatus);
};

#endif
