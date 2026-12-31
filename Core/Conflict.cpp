
#include "Conflict.h"


Conflict::Conflict()
    : filePath(""),
    oursContent(""),
    theirsContent(""),
    oursExists(true),
    theirsExists(true),
    resolved(false) {
}


// --------------------------------------------------
// Constructor
// --------------------------------------------------

Conflict::Conflict(
    const string& filePath,
    const string& oursContent,
    const string& theirsContent,
    bool oursExists,
    bool theirsExists
)
    : filePath(filePath),
    oursContent(oursContent),
    theirsContent(theirsContent),
    oursExists(oursExists),
    theirsExists(theirsExists),
    resolved(false) {
}


// --------------------------------------------------
// Getters
// --------------------------------------------------

const string& Conflict::getFilePath() const {

    return filePath;
}


const string& Conflict::getOursContent() const {

    return oursContent;
}


const string& Conflict::getTheirsContent() const {

    return theirsContent;
}


bool Conflict::getOursExists() const {

    return oursExists;
}


bool Conflict::getTheirsExists() const {

    return theirsExists;
}


bool Conflict::isResolved() const {

    return resolved;
}


// --------------------------------------------------
// Setters
// --------------------------------------------------

void Conflict::setFilePath(const string& filePath) {

    this->filePath = filePath;
}


void Conflict::setOursContent(const string& content) {

    oursContent = content;
}


void Conflict::setTheirsContent(const string& content) {

    theirsContent = content;
}


void Conflict::setOursExists(bool exists) {

    oursExists = exists;
}


void Conflict::setTheirsExists(bool exists) {

    theirsExists = exists;
}


void Conflict::setResolved(bool resolved) {

    this->resolved = resolved;
}
