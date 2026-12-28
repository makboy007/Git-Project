
#ifndef CONFIG_H
#define CONFIG_H

#include <string>

using namespace std;

class Config {
private:
    string authorName;
    string authorEmail;

public:
    Config();
    bool setAuthor(
        const string& name,
        const string& email
    );

    const string& getAuthorName() const;

    const string& getAuthorEmail() const;

    bool hasAuthor() const;
};

#endif
