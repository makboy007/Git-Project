
#ifndef CONFLICT_H
#define CONFLICT_H

#include <string>

using namespace std;

class Conflict {
private:
    string filePath;
    string oursContent;
    string theirsContent;
    bool resolved;

public:
    Conflict();
    Conflict(
        const string& filePath,
        const string& oursContent,
        const string& theirsContent
    );
    const string& getFilePath() const;
    const string& getOursContent() const;
    const string& getTheirsContent() const;
    bool isResolved() const;

    void setFilePath(const string& filePath);
    void setOursContent(const string& content);
    void setTheirsContent(const string& content);
    void setResolved(bool resolved);
};

#endif
