
#include "DiffEngine.h"


// --------------------------------------------------
// Compare Three File Versions
// --------------------------------------------------

DiffResult DiffEngine::compare(
    const string& baseContent,
    bool baseExists,

    const string& oursContent,
    bool oursExists,

    const string& theirsContent,
    bool theirsExists
) const {

    DiffResult result;

    // --------------------------------------------------
    // Case 1: Both sides have the same state and content
    // --------------------------------------------------

    if (oursExists == theirsExists &&
        (!oursExists || oursContent == theirsContent)) {

        result.status = baseExists
            ? (oursExists && oursContent == baseContent
                ? DiffStatus::Unchanged
                : (oursExists ? DiffStatus::Modified
                    : DiffStatus::Deleted))
            : (oursExists ? DiffStatus::Added
                : DiffStatus::Unchanged);

        result.fileExists = oursExists;

        if (oursExists) {
            result.mergedContent = oursContent;
        }

        return result;
    }


    // --------------------------------------------------
    // Case 2: Ours is unchanged from Base
    // --------------------------------------------------

    bool oursUnchanged =
        (oursExists == baseExists) &&
        (!baseExists || oursContent == baseContent);

    if (oursUnchanged) {

        result.fileExists = theirsExists;
        result.mergedContent = theirsContent;

        if (!baseExists && theirsExists) {
            result.status = DiffStatus::Added;
        }
        else if (baseExists && !theirsExists) {
            result.status = DiffStatus::Deleted;
        }
        else if (theirsExists && theirsContent != baseContent) {
            result.status = DiffStatus::Modified;
        }
        else {
            result.status = DiffStatus::Unchanged;
        }

        return result;
    }


    // --------------------------------------------------
    // Case 3: Theirs is unchanged from Base
    // --------------------------------------------------

    bool theirsUnchanged =
        (theirsExists == baseExists) &&
        (!baseExists || theirsContent == baseContent);

    if (theirsUnchanged) {

        result.fileExists = oursExists;
        result.mergedContent = oursContent;

        if (!baseExists && oursExists) {
            result.status = DiffStatus::Added;
        }
        else if (baseExists && !oursExists) {
            result.status = DiffStatus::Deleted;
        }
        else if (oursExists && oursContent != baseContent) {
            result.status = DiffStatus::Modified;
        }
        else {
            result.status = DiffStatus::Unchanged;
        }

        return result;
    }


    // --------------------------------------------------
    // Case 4: Both sides changed differently
    // --------------------------------------------------

    result.status = DiffStatus::Conflict;

    // در حالت تعارض، انتخاب محتوا به مرحله حل تعارض واگذار می‌شود.
    result.fileExists = oursExists;
    result.mergedContent = oursContent;

    return result;
}
