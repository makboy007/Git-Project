
#ifndef BRANCH_H
#define BRANCH_H

#include <string>

using namespace std;

class Branch {
private:
    string name;
    string headCommitId;

public:
    Branch(const string& name, const string& headCommitId = "");

    const string& getName() const;
    const string& getHeadCommitId() const;

    void setHeadCommitId(const string& commitId);

    bool hasCommit() const;
};

#endif
