
#include "Config.h"

Config::Config() {
    authorName = "";
    authorEmail = "";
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
