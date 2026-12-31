
#include "MergeState.h"

#include <sstream>
#include <stdexcept>


MergeState::MergeState()
    : sourceBranch(""),
    targetBranch(""),
    baseCommitId(""),
    targetCommitId(""),
    sourceCommitId(""),
    active(false) {
}


// --------------------------------------------------
// Start Merge
// --------------------------------------------------

bool MergeState::startMerge(
    const string& sourceBranch,
    const string& targetBranch,
    const string& baseCommitId,
    const string& targetCommitId,
    const string& sourceCommitId
) {

    if (active ||
        sourceBranch.empty() ||
        targetBranch.empty() ||
        sourceBranch == targetBranch ||
        baseCommitId.empty() ||
        targetCommitId.empty() ||
        sourceCommitId.empty()) {

        return false;
    }

    clear();

    this->sourceBranch = sourceBranch;
    this->targetBranch = targetBranch;

    this->baseCommitId = baseCommitId;
    this->targetCommitId = targetCommitId;
    this->sourceCommitId = sourceCommitId;

    active = true;

    return true;
}


// --------------------------------------------------
// Start Merge - Compatibility
// --------------------------------------------------

bool MergeState::startMerge(
    const string& sourceBranch,
    const string& targetBranch
) {

    if (active ||
        sourceBranch.empty() ||
        targetBranch.empty() ||
        sourceBranch == targetBranch) {

        return false;
    }

    clear();

    this->sourceBranch = sourceBranch;
    this->targetBranch = targetBranch;

    active = true;

    return true;
}


// --------------------------------------------------
// Add Conflict
// --------------------------------------------------

bool MergeState::addConflict(
    const Conflict& conflict
) {

    if (!active || conflict.getFilePath().empty()) {
        return false;
    }

    for (int i = 0; i < conflicts.size(); i++) {

        if (conflicts[i].getFilePath() ==
            conflict.getFilePath()) {

            return false;
        }
    }

    conflicts.add(conflict);

    return true;
}


// --------------------------------------------------
// Get Conflict
// --------------------------------------------------

Conflict MergeState::getConflict(int index) const {

    return conflicts.get(index);
}


// --------------------------------------------------
// Resolve Conflict
// --------------------------------------------------

bool MergeState::resolveConflict(
    const string& filePath
) {

    if (!active || filePath.empty()) {
        return false;
    }

    for (int i = 0; i < conflicts.size(); i++) {

        if (conflicts[i].getFilePath() == filePath) {

            if (conflicts[i].isResolved()) {
                return false;
            }

            conflicts[i].setResolved(true);

            return true;
        }
    }

    return false;
}


// --------------------------------------------------
// Check Unresolved Conflicts
// --------------------------------------------------

bool MergeState::hasUnresolvedConflicts() const {

    for (int i = 0; i < conflicts.size(); i++) {

        if (!conflicts[i].isResolved()) {
            return true;
        }
    }

    return false;
}


// --------------------------------------------------
// Is Active
// --------------------------------------------------

bool MergeState::isActive() const {

    return active;
}


// --------------------------------------------------
// Finish Merge
// --------------------------------------------------

bool MergeState::finishMerge() {

    if (!active || hasUnresolvedConflicts()) {
        return false;
    }

    active = false;

    return true;
}


// --------------------------------------------------
// Clear
// --------------------------------------------------

void MergeState::clear() {

    sourceBranch = "";
    targetBranch = "";

    baseCommitId = "";
    targetCommitId = "";
    sourceCommitId = "";

    conflicts.clear();

    active = false;
}


// --------------------------------------------------
// Getters
// --------------------------------------------------

const string& MergeState::getSourceBranch() const {

    return sourceBranch;
}


const string& MergeState::getTargetBranch() const {

    return targetBranch;
}


const string& MergeState::getBaseCommitId() const {

    return baseCommitId;
}


const string& MergeState::getTargetCommitId() const {

    return targetCommitId;
}


const string& MergeState::getSourceCommitId() const {

    return sourceCommitId;
}


int MergeState::getConflictCount() const {

    return conflicts.size();
}


// --------------------------------------------------
// Serialize
// --------------------------------------------------

bool MergeState::serialize(string& output) const {

    output.clear();

    if (!active) {
        return true;
    }

    ostringstream stream;

    // نسخه دوم فرمت ذخیره‌سازی
    stream << "MYGIT_MERGE_2\n";

    // نوشتن رشته با قالب طول + محتوا
    auto writeString = [&stream](const string& value) {

        stream << value.size() << '\n';
        stream.write(
            value.data(),
            static_cast<streamsize>(value.size())
        );

        stream << '\n';
        };

    writeString(sourceBranch);
    writeString(targetBranch);

    writeString(baseCommitId);
    writeString(targetCommitId);
    writeString(sourceCommitId);

    stream << conflicts.size() << '\n';

    for (int i = 0; i < conflicts.size(); i++) {

        const Conflict& conflict = conflicts[i];

        writeString(conflict.getFilePath());

        writeString(conflict.getOursContent());
        writeString(conflict.getTheirsContent());

        stream << (conflict.getOursExists() ? 1 : 0) << '\n';
        stream << (conflict.getTheirsExists() ? 1 : 0) << '\n';
        stream << (conflict.isResolved() ? 1 : 0) << '\n';
    }

    if (!stream.good()) {
        return false;
    }

    output = stream.str();

    return true;
}


// --------------------------------------------------
// Deserialize
// --------------------------------------------------

bool MergeState::deserialize(const string& input) {

    size_t position = 0;

    // خواندن یک خط
    auto readLine = [&input, &position](string& value) {

        if (position > input.size()) {
            return false;
        }

        size_t end = input.find('\n', position);

        if (end == string::npos) {
            return false;
        }

        value = input.substr(position, end - position);

        position = end + 1;

        return true;
        };


    // خواندن رشته با قالب طول + محتوا
    auto readString = [&input, &position](string& value) {

        if (position > input.size()) {
            return false;
        }

        size_t end = input.find('\n', position);

        if (end == string::npos) {
            return false;
        }

        string lengthText =
            input.substr(position, end - position);

        if (lengthText.empty()) {
            return false;
        }

        unsigned long long length = 0;

        try {

            size_t parsed = 0;

            length = stoull(lengthText, &parsed);

            if (parsed != lengthText.size()) {
                return false;
            }
        }
        catch (...) {
            return false;
        }

        position = end + 1;

        if (length > input.size() - position) {
            return false;
        }

        value.assign(
            input.data() + position,
            static_cast<size_t>(length)
        );

        position += static_cast<size_t>(length);

        if (position >= input.size() ||
            input[position] != '\n') {

            return false;
        }

        position++;

        return true;
        };


    string header;

    if (!readLine(header)) {
        return false;
    }

    bool oldFormat = (header == "MYGIT_MERGE_1");

    if (!oldFormat && header != "MYGIT_MERGE_2") {
        return false;
    }


    string loadedSource;
    string loadedTarget;

    string loadedBase;
    string loadedTargetCommit;
    string loadedSourceCommit;


    if (!readString(loadedSource) ||
        !readString(loadedTarget)) {

        return false;
    }


    // نسخه دوم شناسه کامیت‌ها را نیز ذخیره می‌کند.
    if (!oldFormat) {

        if (!readString(loadedBase) ||
            !readString(loadedTargetCommit) ||
            !readString(loadedSourceCommit)) {

            return false;
        }
    }


    if (loadedSource.empty() ||
        loadedTarget.empty() ||
        loadedSource == loadedTarget) {

        return false;
    }


    string countText;

    if (!readLine(countText)) {
        return false;
    }

    int count = -1;

    try {

        size_t parsed = 0;

        count = stoi(countText, &parsed);

        if (parsed != countText.size() ||
            count < 0 ||
            count > 100000) {

            return false;
        }
    }
    catch (...) {
        return false;
    }


    MergeState loadedState;

    bool started = false;

    if (oldFormat) {

        started = loadedState.startMerge(
            loadedSource,
            loadedTarget
        );
    }
    else {

        started = loadedState.startMerge(
            loadedSource,
            loadedTarget,
            loadedBase,
            loadedTargetCommit,
            loadedSourceCommit
        );
    }

    if (!started) {
        return false;
    }


    // بازیابی تعارض‌ها
    for (int i = 0; i < count; i++) {

        string path;
        string ours;
        string theirs;

        if (!readString(path) ||
            !readString(ours) ||
            !readString(theirs)) {

            return false;
        }

        bool oursExists = true;
        bool theirsExists = true;

        string value;

        if (!oldFormat) {

            if (!readLine(value) ||
                (value != "0" && value != "1")) {

                return false;
            }

            oursExists = (value == "1");

            if (!readLine(value) ||
                (value != "0" && value != "1")) {

                return false;
            }

            theirsExists = (value == "1");
        }

        if (!readLine(value) ||
            (value != "0" && value != "1")) {

            return false;
        }

        bool resolved = (value == "1");

        Conflict conflict(
            path,
            ours,
            theirs,
            oursExists,
            theirsExists
        );

        if (!loadedState.addConflict(conflict)) {
            return false;
        }

        if (resolved) {

            if (!loadedState.resolveConflict(path)) {
                return false;
            }
        }
    }


    // بررسی اینکه داده اضافی یا ناقص وجود نداشته باشد.
    if (position != input.size()) {
        return false;
    }

    // فقط پس از بازیابی کامل، وضعیت فعلی تغییر می‌کند.
    *this = loadedState;

    return true;
}
