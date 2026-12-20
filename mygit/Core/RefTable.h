#ifndef REF_TABLE_H
#define REF_TABLE_H

#include <string>
#include "../DataStructures/MyHashMap.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class RefTable
{
private:
    MyHashMap<std::string, std::string> refs;

public:
  
    void setRef(const std::string& branchName, const std::string& commitId)
    {
        refs.put(branchName, commitId);
    }

    bool hasRef(const std::string& branchName) const
    {
        return refs.containsKey(branchName);
    }

    const std::string& getRef(const std::string& branchName) const
    {
        if (!refs.containsKey(branchName))
        {
            throw NotFoundException("Branch not found: " + branchName);
        }
        return refs.get(branchName);
    }

    int size() const
    {
        return refs.size();
    }

    bool isEmpty() const
    {
        return refs.isEmpty();
    }

    void clear()
    {
        refs.clear();
    }

    MyArrayList<std::string> getBranchNames() const
    {
        return refs.keys();
    }
};

#endif
