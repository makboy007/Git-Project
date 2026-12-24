
#ifndef HASHER_H
#define HASHER_H

#include <string>
#include <cstdint>

#include "../Core/Commit.h"

using namespace std;

class Hasher {
private:

    // محاسبه SHA-1 روی داده خام
    static string sha1(const string& data);

    // اضافه کردن یک فیلد با طول مشخص
    static void appendField(
        string& data,
        const string& field
    );

public:

    // تولید هش Blob برای محتوای فایل
    static string hashBlob(const string& content);

    // تولید هش برای اطلاعات Commit
    static string hashCommit(const Commit& commit);
};

#endif
