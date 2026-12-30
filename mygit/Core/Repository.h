#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "Commit.h"
#include "RefTable.h"
#include "../DataStructures/BST.h"
#include "../DataStructures/BranchTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class Repository
{
private:
    BST<std::string, Commit> commits;
    BranchTree branchTree;
    RefTable refTable;
    std::string head;
    bool initialized;              

public:
    Repository()
    {
        head = "";
        initialized = false;
    }

    bool isInitialized() const
    {
        return initialized;
    }

    void setInitialized(bool value)
    {
        initialized = value;
    }

    void requireInitialized() const
    {
        if (!initialized)
        {
            throw NotInitializedException("This folder is not a repository. Run \"git init\" first");
        }
    }

    const std::string& getHead() const
    {
        return head;
    }

    void setHead(const std::string& value)
    {
        head = value;
    }

    bool isHeadDetached() const
    {
        return head.substr(0, 5) != "ref: ";
    }

    std::string getCurrentBranchName() const
    {
        if (isHeadDetached())
        {
            throw DetachedHeadException("HEAD is detached: there is no current branch");
        }
        return head.substr(5);
    }

    std::string getHeadCommitId() const
    {
        if (isHeadDetached())
        {
            return head;
        }
        std::string branch = getCurrentBranchName();
        if (!refTable.hasRef(branch))
        {
            return "";
        }
        return refTable.getRef(branch);
    }

    bool hasHeadCommit() const
    {
        return !getHeadCommitId().empty();
    }

    const Commit& getHeadCommit() const
    {
        if (!hasHeadCommit())
        {
            throw NotFoundException("There is no commit yet");
        }
        return getCommit(getHeadCommitId());
    }

    Commit getLastCommit() const
    {
        if (!hasHeadCommit())
        {
            return Commit();
        }
        return getHeadCommit();
    }

    bool isInHistory(const std::string& headId, const std::string& wantedId) const
    {
        std::string id = headId;
        while (id != "" && id != wantedId)
        {
            id = getCommit(id).getParentHash();
        }
        return id == wantedId;
    }

    void addCommit(const Commit& commit)
    {
        commits.put(commit.getHash(), commit);
    }

    bool hasCommit(const std::string& id) const
    {
        return commits.containsKey(id);
    }

    const Commit& getCommit(const std::string& id) const
    {
        if (!commits.containsKey(id))
        {
            throw NotFoundException("Commit not found: " + id);
        }
        return commits.get(id);
    }

    MyArrayList<Commit> getAllCommits() const
    {
        return commits.values();
    }

    int getCommitCount() const
    {
        return commits.size();
    }

    BranchTree& getBranchTree()
    {
        return branchTree;
    }

    RefTable& getRefTable()
    {
        return refTable;
    }

    void clear()
    {
        commits.clear();
        branchTree.clear();
        refTable.clear();
        head = "";
        initialized = false;
    }
};

#endif
