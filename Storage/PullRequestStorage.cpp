
#include "PullRequestStorage.h"

#include <filesystem>
#include <fstream>
#include <iomanip>

using namespace std;
namespace fs = std::filesystem;

PullRequestStorage::PullRequestStorage(const string& projectPath) {
    setProjectPath(projectPath);
}

void PullRequestStorage::setProjectPath(const string& projectPath) {
    repositoryPath = projectPath;
}

string PullRequestStorage::getRequestPath(int id) const {
    return (fs::path(repositoryPath) /
        ".mygit" / "pull-requests" /
        (to_string(id) + ".pr")).string();
}

bool PullRequestStorage::save(const PullRequest& request) const {
    if (request.getId() <= 0 ||
        request.getTitle().empty() ||
        request.getSourceBranch().empty() ||
        request.getTargetBranch().empty()) {
        return false;
    }

    try {
        fs::path directory =
            fs::path(repositoryPath) / ".mygit" / "pull-requests";

        fs::create_directories(directory);

        ofstream file(getRequestPath(request.getId()));

        if (!file.is_open()) {
            return false;
        }

        file << "MYGIT_PULL_REQUEST 1\n";
        file << request.getId() << "\n";
        file << quoted(request.getTitle()) << "\n";
        file << quoted(request.getSourceBranch()) << "\n";
        file << quoted(request.getTargetBranch()) << "\n";
        file << quoted(request.getStatus()) << "\n";

        return file.good();
    }
    catch (const fs::filesystem_error&) {
        return false;
    }
}

bool PullRequestStorage::load(int id, PullRequest& request) const {
    if (id <= 0) {
        return false;
    }

    ifstream file(getRequestPath(id));

    if (!file.is_open()) {
        return false;
    }

    string header;
    int version;
    int requestId;
    string title;
    string sourceBranch;
    string targetBranch;
    string status;

    file >> header >> version;

    if (header != "MYGIT_PULL_REQUEST" || version != 1) {
        return false;
    }

    file >> requestId;
    file >> quoted(title);
    file >> quoted(sourceBranch);
    file >> quoted(targetBranch);
    file >> quoted(status);

    if (!file.good() && !file.eof()) {
        return false;
    }

    if (requestId != id ||
        title.empty() ||
        sourceBranch.empty() ||
        targetBranch.empty()) {
        return false;
    }

    request = PullRequest(
        requestId,
        title,
        sourceBranch,
        targetBranch,
        status
    );

    return true;
}

bool PullRequestStorage::updateStatus(
    int id,
    const string& status
) const {
    PullRequest request(
        id,
        "temporary",
        "temporary",
        "temporary"
    );

    if (!load(id, request)) {
        return false;
    }

    request.setStatus(status);

    if (request.getStatus() != status) {
        return false;
    }

    return save(request);
}

bool PullRequestStorage::getRequestIds(
    int*& ids,
    int& count
) const {
    ids = nullptr;
    count = 0;

    fs::path directory =
        fs::path(repositoryPath) / ".mygit" / "pull-requests";

    try {
        if (!fs::exists(directory)) {
            return true;
        }

        for (const fs::directory_entry& entry :
            fs::directory_iterator(directory)) {

            if (!entry.is_regular_file() ||
                entry.path().extension() != ".pr") {
                continue;
            }

            string idText = entry.path().stem().string();

            try {
                int id = stoi(idText);

                if (id > 0) {
                    count++;
                }
            }
            catch (...) {
                // فایل‌هایی با نام نامعتبر نادیده گرفته می‌شوند.
            }
        }

        if (count == 0) {
            return true;
        }

        ids = new int[count];
        int index = 0;

        for (const fs::directory_entry& entry :
            fs::directory_iterator(directory)) {

            if (!entry.is_regular_file() ||
                entry.path().extension() != ".pr") {
                continue;
            }

            try {
                int id = stoi(entry.path().stem().string());

                if (id > 0) {
                    ids[index] = id;
                    index++;
                }
            }
            catch (...) {
                // فایل‌هایی با نام نامعتبر نادیده گرفته می‌شوند.
            }
        }

        count = index;
        return true;
    }
    catch (const fs::filesystem_error&) {
        delete[] ids;
        ids = nullptr;
        count = 0;
        return false;
    }
}

int PullRequestStorage::getNextId() const {
    int* ids = nullptr;
    int count = 0;

    if (!getRequestIds(ids, count)) {
        return 1;
    }

    int maxId = 0;

    for (int i = 0; i < count; i++) {
        if (ids[i] > maxId) {
            maxId = ids[i];
        }
    }

    delete[] ids;

    return maxId + 1;
}
