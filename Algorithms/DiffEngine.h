
#ifndef DIFF_ENGINE_H
#define DIFF_ENGINE_H

#include <string>

using namespace std;

// وضعیت نتیجه مقایسه فایل
enum class DiffStatus {
    Unchanged,
    Modified,
    Added,
    Deleted,
    Conflict
};

// اطلاعات نتیجه مقایسه
struct DiffResult {

    DiffStatus status;

    // محتوای نهایی پیشنهادی برای فایل
    string mergedContent;

    // آیا فایل باید در نتیجه نهایی وجود داشته باشد؟
    bool fileExists;

    DiffResult()
        : status(DiffStatus::Unchanged),
        fileExists(false) {
    }
};

class DiffEngine {

public:

    // مقایسه سه نسخه از یک فایل
    DiffResult compare(
        const string& baseContent,
        bool baseExists,

        const string& oursContent,
        bool oursExists,

        const string& theirsContent,
        bool theirsExists
    ) const;
};

#endif
