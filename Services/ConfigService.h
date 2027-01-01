
#ifndef CONFIG_SERVICE_H
#define CONFIG_SERVICE_H

#include "../Core/Config.h"
#include "../Core/IConfigDataSource.h"

#include <string>

class ConfigService {
private:
    Config& config;
    IConfigDataSource& dataSource;

public:
    ConfigService(
        Config& config,
        IConfigDataSource& dataSource
    );

    // ثبت اطلاعات نویسنده
    bool registerUser(
        const std::string& name,
        const std::string& email
    );

    // بازیابی تنظیمات
    bool loadConfig();

    // بررسی ثبت بودن نویسنده
    bool hasRegisteredUser() const;

    const std::string& getAuthorName() const;
    const std::string& getAuthorEmail() const;

    // تنظیم مسیر ریموت
    bool setRemotePath(const std::string& path);

    // دریافت مسیر ریموت
    const std::string& getRemotePath() const;

    // بررسی وجود مسیر ریموت
    bool hasRemote() const;

    // پاک کردن مسیر ریموت
    bool clearRemotePath();

    // تغییر مسیر فایل تنظیمات مخزن فعال
    void setProjectPath(const std::string& projectPath);
};

#endif
