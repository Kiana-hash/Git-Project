#ifndef BRANCH_H
#define BRANCH_H

#include <string>

class Branch
{
private:
    std::string name;
    std::string parentName;     
    std::string forkCommitId;    
    std::string latestCommitId;   

public:
    Branch()
    {
        name = "";
        parentName = "";
        forkCommitId = "";
        latestCommitId = "";
    }

    Branch(const std::string& branchName, const std::string& parent, const std::string& forkCommit,
           const std::string& latestCommit)
    {
        name = branchName;
        parentName = parent;
        forkCommitId = forkCommit;
        latestCommitId = latestCommit;
    }

    const std::string& getName() const
    {
        return name;
    }

    const std::string& getParentName() const
    {
        return parentName;
    }

    const std::string& getForkCommitId() const
    {
        return forkCommitId;
    }

    const std::string& getLatestCommitId() const
    {
        return latestCommitId;
    }

    void setLatestCommitId(const std::string& id)
    {
        latestCommitId = id;
    }
};

#endif
