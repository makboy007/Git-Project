
#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>

class FileManager {
public:

    // بررسی وجود فایل یا پوشه
    static bool exists(const std::string& path);

    // بررسی نوع مسیر
    static bool isFile(const std::string& path);
    static bool isDirectory(const std::string& path);

    // ایجاد پوشه
    static bool createDirectory(const std::string& path);
    static bool createDirectories(const std::string& path);

    // خواندن و نوشتن فایل متنی
    static bool readFile(
        const std::string& path,
        std::string& content
    );

    static bool writeFile(
        const std::string& path,
        const std::string& content
    );

    // کپی فایل
    static bool copyFile(
        const std::string& sourcePath,
        const std::string& destinationPath
    );

    // حذف فایل و پوشه
    static bool removeFile(const std::string& path);
    static bool removeDirectory(const std::string& path);
};

#endif
