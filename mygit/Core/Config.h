#ifndef CONFIG_H
#define CONFIG_H

#include <string>

class Config
{
private:
    std::string userName;
    std::string userEmail;
    std::string remotePath;

public:

    Config()
    {
        userName = "";
        userEmail = "";
        remotePath = "";
    }

    void setUser(const std::string& name, const std::string& email)
    {
        userName = name;
        userEmail = email;
    }

    void setRemotePath(const std::string& path)
    {
        remotePath = path;
    }

    const std::string& getUserName() const
    {
        return userName;
    }

    const std::string& getUserEmail() const
    {
        return userEmail;
    }

    const std::string& getRemotePath() const
    {
        return remotePath;
    }

 
    bool isRegistered() const
    {
        return !userName.empty() && !userEmail.empty();
    }

    bool hasRemote() const
    {
        return !remotePath.empty();
    }

    std::string getAuthorText() const
    {
        return userName + " <" + userEmail + ">";
    }
};

#endif
