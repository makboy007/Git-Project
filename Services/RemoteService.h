
#ifndef REMOTE_SERVICE_H
#define REMOTE_SERVICE_H

#include <string>
#include "ConfigService.h"

using namespace std;

class RemoteService {
private:
    ConfigService& configService;

    // بررسی معتبر بودن مسیر ریموت
    bool isValidPath(const string& path) const;

public:
    explicit RemoteService(ConfigService& configService);

    // تنظیم مسیر مخزن ریموت
    bool setRemote(const string& path);

    // بررسی وجود ریموت
    bool hasRemote() const;

    // دریافت مسیر ریموت
    const string& getRemotePath() const;

    // حذف مسیر ریموت
    bool removeRemote();
};

#endif
