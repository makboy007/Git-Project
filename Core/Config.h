
#ifndef CONFIG_H
#define CONFIG_H

#include <string>

using namespace std;

class Config {
private:
    string authorName;
    string authorEmail;
    string remotePath;

public:
    Config();

    // تنظیم اطلاعات نویسنده
    bool setAuthor(
        const string& name,
        const string& email
    );

    // دریافت اطلاعات نویسنده
    const string& getAuthorName() const;
    const string& getAuthorEmail() const;

    // بررسی ثبت بودن نویسنده
    bool hasAuthor() const;

    // تنظیم مسیر مخزن ریموت
    bool setRemotePath(const string& path);

    // دریافت مسیر مخزن ریموت
    const string& getRemotePath() const;

    // بررسی ثبت بودن مسیر ریموت
    bool hasRemote() const;

    // پاک کردن مسیر ریموت
    void clearRemotePath();
};

#endif
