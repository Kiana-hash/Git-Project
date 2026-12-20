#ifndef STAGING_AREA_H
#define STAGING_AREA_H

#include <string>
#include "StagedEntry.h"
#include "../DataStructures/AVLTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class StagingArea
{
private:
    AVLTree<std::string, StagedEntry> entries;   

public:
   
    void stage(const StagedEntry& entry)
    {
        entries.put(entry.getPath(), entry);
    }

    bool unstage(const std::string& path)
    {
        return entries.remove(path);
    }

    bool contains(const std::string& path) const
    {
        return entries.containsKey(path);
    }

    const StagedEntry& get(const std::string& path) const
    {
        if (!entries.containsKey(path))
        {
            throw NotFoundException("File is not staged: " + path);
        }
        return entries.get(path);
    }

    int size() const
    {
        return entries.size();
    }

    bool isEmpty() const
    {
        return entries.isEmpty();
    }

    void clear()
    {
        entries.clear();
    }

    MyArrayList<StagedEntry> getEntries() const
    {
        return entries.values();
    }
};

#endif
