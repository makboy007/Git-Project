
#include "Config.h"

Config::Config() {
    authorName = "";
    authorEmail = "";
    remotePath = "";
}

bool Config::setAuthor(
    const string& name,
    const string& email
) {
    if (name.empty()) {
        return false;
    }

    if (email.find('@') == string::npos) {
        return false;
    }

    authorName = name;
    authorEmail = email;

    return true;
}

const string& Config::getAuthorName() const {
    return authorName;
}

const string& Config::getAuthorEmail() const {
    return authorEmail;
}

bool Config::hasAuthor() const {
    return !authorName.empty() &&
        !authorEmail.empty() &&
        authorEmail.find('@') != string::npos;
}

bool Config::setRemotePath(const string& path) {
    if (path.empty()) {
        return false;
    }

    if (path.find('\n') != string::npos ||
        path.find('\r') != string::npos) {
        return false;
    }

    remotePath = path;

    return true;
}

const string& Config::getRemotePath() const {
    return remotePath;
}

bool Config::hasRemote() const {
    return !remotePath.empty();
}

void Config::clearRemotePath() {
    remotePath.clear();
}
