#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include "TrackedFile.h"
#include "../DataStructures/AVLTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class Commit
{
private:
    std::string hash;
    std::string parentHash;
    std::string author;
    long long timestamp;
    std::string message;
    AVLTree<std::string, TrackedFile> files;   

public:
    
    Commit()
    {
        hash = "";
        parentHash = "";
        author = "";
        timestamp = 0;
        message = "";
    }

    Commit(const std::string& commitHash, const std::string& parent, const std::string& commitAuthor,
           long long time, const std::string& commitMessage)
    {
        hash = commitHash;
        parentHash = parent;
        author = commitAuthor;
        timestamp = time;
        message = commitMessage;
    }

    const std::string& getHash() const
    {
        return hash;
    }

    const std::string& getParentHash() const
    {
        return parentHash;
    }

    const std::string& getAuthor() const
    {
        return author;
    }

    long long getTimestamp() const
    {
        return timestamp;
    }

    const std::string& getMessage() const
    {
        return message;
    }

    bool isFirstCommit() const
    {
        return parentHash.empty();
    }

    void addFile(const TrackedFile& file)
    {
        files.put(file.getPath(), file);
    }

    bool hasFile(const std::string& path) const
    {
        return files.containsKey(path);
    }

    const TrackedFile& getFile(const std::string& path) const
    {
        if (!files.containsKey(path))
        {
            throw NotFoundException("File not found in commit: " + path);
        }
        return files.get(path);
    }

    MyArrayList<TrackedFile> getFileList() const
    {
        return files.values();
    }

    int getFileCount() const
    {
        return files.size();
    }
};

#endif
