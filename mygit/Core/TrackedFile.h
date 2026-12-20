#ifndef TRACKED_FILE_H
#define TRACKED_FILE_H

#include <string>

class TrackedFile
{
private:
    std::string path;
    std::string hash;
    std::string sourceCommitId;

public:
  
    TrackedFile()
    {
        path = "";
        hash = "";
        sourceCommitId = "";
    }

    TrackedFile(const std::string& filePath, const std::string& fileHash, const std::string& source)
    {
        path = filePath;
        hash = fileHash;
        sourceCommitId = source;
    }

    const std::string& getPath() const
    {
        return path;
    }

    const std::string& getHash() const
    {
        return hash;
    }

    const std::string& getSourceCommitId() const
    {
        return sourceCommitId;
    }

    void setSourceCommitId(const std::string& id)
    {
        sourceCommitId = id;
    }
};

#endif
