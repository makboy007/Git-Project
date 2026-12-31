
#ifndef CONFLICT_H
#define CONFLICT_H

#include <string>

using namespace std;

class Conflict {

private:

    string filePath;

    string oursContent;
    string theirsContent;

    bool oursExists;
    bool theirsExists;

    bool resolved;

public:

    Conflict();

    Conflict(
        const string& filePath,
        const string& oursContent,
        const string& theirsContent,
        bool oursExists = true,
        bool theirsExists = true
    );

    // Getters
    const string& getFilePath() const;

    const string& getOursContent() const;
    const string& getTheirsContent() const;

    bool getOursExists() const;
    bool getTheirsExists() const;

    bool isResolved() const;

    // Setters
    void setFilePath(const string& filePath);

    void setOursContent(const string& content);
    void setTheirsContent(const string& content);

    void setOursExists(bool exists);
    void setTheirsExists(bool exists);

    void setResolved(bool resolved);
};

#endif
