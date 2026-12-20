
#include "Conflict.h"
Conflict::Conflict() {
    filePath = "";
    oursContent = "";
    theirsContent = "";
    resolved = false;
}

Conflict::Conflict(
    const string& filePath,
    const string& oursContent,
    const string& theirsContent
) {
    this->filePath = filePath;
    this->oursContent = oursContent;
    this->theirsContent = theirsContent;
    resolved = false;
}

const string& Conflict::getFilePath() const {
    return filePath;
}

const string& Conflict::getOursContent() const {
    return oursContent;
}

const string& Conflict::getTheirsContent() const {
    return theirsContent;
}

bool Conflict::isResolved() const {
    return resolved;
}

void Conflict::setFilePath(const string& filePath) {
    this->filePath = filePath;
}

void Conflict::setOursContent(const string& content) {
    oursContent = content;
}

void Conflict::setTheirsContent(const string& content) {
    theirsContent = content;
}

void Conflict::setResolved(bool resolved) {
    this->resolved = resolved;
}
