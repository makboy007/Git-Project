#ifndef HISTORY_SERVICE_H
#define HISTORY_SERVICE_H

#include <string>
#include <iostream>

#include "../Core/Repository.h"
#include "../Core/Commit.h"
#include "../DataStructures/MyPriorityQueue.h"

using namespace std;

class HistoryService {

private:

    Repository& repository;

    // نمایش اطلاعات خلاصه یک کامیت
    void printCommitSummary(
        const Commit& commit,
        ostream& output
    ) const;

    // محاسبه تعداد دفعات تکرار عبارت در متن
    int countOccurrences(
        const string& text,
        const string& keyword
    ) const;

public:

    explicit HistoryService(Repository& repository);

    // نمایش تاریخچه کامیت‌ها
    bool showLog(ostream& output) const;

    // نمایش جزئیات یک کامیت
    bool showCommit(
        const string& commitId,
        ostream& output
    ) const;

    // جستجو در پیام کامیت‌ها
    bool searchCommits(
        const string& keyword,
        ostream& output
    ) const;
};

#endif