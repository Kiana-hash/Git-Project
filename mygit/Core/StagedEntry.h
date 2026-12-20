#ifndef STAGED_ENTRY_H
#define STAGED_ENTRY_H

#include <string>
#include "ChangeType.h"

class StagedEntry
{
private:
    std::string path;
    ChangeType type;
    std::string hash;

public:
    StagedEntry()
    {
        path = "";
        type = ChangeType::ADDED;
        hash = "";
    }

    StagedEntry(const std::string& filePath, ChangeType changeType, const std::string& fileHash)
    {
        path = filePath;
        type = changeType;
        hash = fileHash;
    }

    const std::string& getPath() const
    {
        return path;
    }

    ChangeType getType() const
    {
        return type;
    }

    const std::string& getHash() const
    {
        return hash;
    }
};

#endif
