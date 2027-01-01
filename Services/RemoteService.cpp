
#include "RemoteService.h"

RemoteService::RemoteService(ConfigService& configService)
    : configService(configService) {
}


// --------------------------------------------------
// Path Validation
// --------------------------------------------------

bool RemoteService::isValidPath(const string& path) const {

    if (path.empty()) {
        return false;
    }

    if (path.find('\n') != string::npos ||
        path.find('\r') != string::npos) {
        return false;
    }

    return true;
}


// --------------------------------------------------
// Set Remote
// --------------------------------------------------

bool RemoteService::setRemote(const string& path) {

    if (!isValidPath(path)) {
        return false;
    }

    return configService.setRemotePath(path);
}


// --------------------------------------------------
// Check Remote
// --------------------------------------------------

bool RemoteService::hasRemote() const {

    return configService.hasRemote();
}


// --------------------------------------------------
// Get Remote Path
// --------------------------------------------------

const string& RemoteService::getRemotePath() const {

    return configService.getRemotePath();
}


// --------------------------------------------------
// Remove Remote
// --------------------------------------------------

bool RemoteService::removeRemote() {

    if (!configService.hasRemote()) {
        return false;
    }

    return configService.clearRemotePath();
}
