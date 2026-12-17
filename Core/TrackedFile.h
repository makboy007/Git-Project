
#ifndef TRACKED_FILE_H
#define TRACKED_FILE_H

#include <string>

class TrackedFile {
private:
    std::string path;
    std::string contentHash;
    std::string sourceCommitId;

public:
    TrackedFile();

    TrackedFile(
        const std::string& path,
        const std::string& contentHash,
        const std::string& sourceCommitId = ""
    );

    const std::string& getPath() const;
    const std::string& getContentHash() const;
    const std::string& getSourceCommitId() const;

    void setPath(const std::string& path);
    void setContentHash(const std::string& hash);
    void setSourceCommitId(const std::string& commitId);

    // بررسی وجود نسخه فیزیکی در کامیت فعلی
    bool hasPhysicalCopy() const;
};

#endif
