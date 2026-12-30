#ifndef CONFLICT_H
#define CONFLICT_H

#include <string>

class Conflict
{
private:
    std::string path;
    std::string oursHash;      
    std::string theirsHash;    

public:
    Conflict()
    {
    }

    Conflict(const std::string& filePath, const std::string& ours, const std::string& theirs)
    {
        path = filePath;
        oursHash = ours;
        theirsHash = theirs;
    }

    const std::string& getPath() const
    {
        return path;
    }

    const std::string& getOursHash() const
    {
        return oursHash;
    }

    const std::string& getTheirsHash() const
    {
        return theirsHash;
    }

    bool isDeletedInOurs() const
    {
        return oursHash.empty();
    }

    bool isDeletedInTheirs() const
    {
        return theirsHash.empty();
    }
};

#endif
