#ifndef PULL_REQUEST_H
#define PULL_REQUEST_H

#include <string>

class PullRequest
{
private:
    int id;
    std::string title;
    std::string sourceBranch;
    std::string targetBranch;
    std::string status;       

public:
    PullRequest()
    {
        id = 0;
    }

    PullRequest(int requestId, const std::string& requestTitle, const std::string& source,
                const std::string& target, const std::string& requestStatus)
    {
        id = requestId;
        title = requestTitle;
        sourceBranch = source;
        targetBranch = target;
        status = requestStatus;
    }

    int getId() const
    {
        return id;
    }

    const std::string& getTitle() const
    {
        return title;
    }

    const std::string& getSourceBranch() const
    {
        return sourceBranch;
    }

    const std::string& getTargetBranch() const
    {
        return targetBranch;
    }

    const std::string& getStatus() const
    {
        return status;
    }

    void setStatus(const std::string& newStatus)
    {
        status = newStatus;
    }

    bool isOpen() const
    {
        return status == "OPEN";
    }
};

#endif
