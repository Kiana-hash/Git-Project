#ifndef COMMIT_SERVICE_H
#define COMMIT_SERVICE_H

#include <string>
#include <chrono>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Repository.h"
#include "../Algorithms/Hasher.h"
#include "../Core/Commit.h"
#include "../Core/TrackedFile.h"
#include "../Core/StagingArea.h"
#include "../Core/StagedEntry.h"
#include "../Core/ChangeType.h"
#include "../Core/Config.h"
#include "../DataStructures/AVLTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class CommitService
{
private:
    IRepositoryStorage* storage;      
    Repository* repository;             
    Hasher hasher;

    // The current time in milliseconds.
    long long nowInMilliseconds() const
    {
        std::chrono::milliseconds ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch());
        return (long long)ms.count();
    }

    bool hasText(const std::string& text) const
    {
        for (int i = 0; i < (int)text.size(); i++)
        {
            if (text[i] != ' ' && text[i] != '\t' && text[i] != '\n')
            {
                return true;
            }
        }
        return false;
    }

public:
    CommitService(IRepositoryStorage* repositoryStorage, Repository* repositoryInMemory)
    {
        storage = repositoryStorage;
        repository = repositoryInMemory;
    }

    std::string commit(const std::string& message)
    {
        repository->requireInitialized();

        if (!hasText(message))
        {
            throw ValidationException("The commit message cannot be empty");
        }

        StagingArea staging = storage->loadStagingArea();
        if (staging.isEmpty())
        {
            throw NothingToCommitException("Nothing to commit: the staging area is empty");
        }

        Config config = storage->loadConfig();
        if (!config.isRegistered())
        {
            throw NotRegisteredException("No author is set. Run \"git register <name> <email>\" first");
        }

        if (repository->isHeadDetached())
        {
            throw DetachedHeadException("HEAD is detached: a commit needs a branch. Use git checkout <branch> first");
        }
        std::string branch = repository->getCurrentBranchName();

        if (storage->loadMergeState() != "")
        {
            throw MergeInProgressException("A merge is in progress: finish it with git conflict resolve first");
        }

        bool hasLast = repository->hasHeadCommit();
        Commit last;
        if (hasLast)
        {
            last = repository->getHeadCommit();         
        }
        std::string parentId = "";
        if (hasLast)
        {
            parentId = last.getHash();
        }

        AVLTree<std::string, TrackedFile> files;     

        if (hasLast)
        {
            MyArrayList<TrackedFile> oldFiles = last.getFileList();
            for (int i = 0; i < oldFiles.size(); i++)
            {
                if (!staging.contains(oldFiles.get(i).getPath()))
                {
                    files.put(oldFiles.get(i).getPath(), oldFiles.get(i));
                }
            }
        }

        MyArrayList<StagedEntry> entries = staging.getEntries();
        for (int i = 0; i < entries.size(); i++)
        {
            const StagedEntry& entry = entries.get(i);
            if (entry.getType() != ChangeType::DELETED)
            {
                files.put(entry.getPath(), TrackedFile(entry.getPath(), entry.getHash(), ""));
            }
        }

        MyArrayList<TrackedFile> allFiles = files.values();       
        MyArrayList<std::string> paths;
        MyArrayList<std::string> fileHashes;
        for (int i = 0; i < allFiles.size(); i++)
        {
            paths.add(allFiles.get(i).getPath());
            fileHashes.add(allFiles.get(i).getHash());
        }

        long long time = nowInMilliseconds();
        std::string author = config.getAuthorText();
        std::string id = hasher.hashCommit(parentId, paths, fileHashes, author, time, message);

        Commit newCommit(id, parentId, author, time, message);
        for (int i = 0; i < allFiles.size(); i++)
        {
            if (allFiles.get(i).getSourceCommitId().empty())
            {
                allFiles.get(i).setSourceCommitId(id);              
            }
            newCommit.addFile(allFiles.get(i));
        }

        storage->saveCommit(newCommit);                          

        repository->addCommit(newCommit);                        
        repository->getBranchTree().addCommit(branch, id);           
        repository->getRefTable().setRef(branch, id);       
        storage->saveRef(branch, id);
        storage->saveBranchTree(repository->getBranchTree());

        storage->clearStaging();

        return "[" + branch + " " + id.substr(0, 7) + "] " + message;
    }
};

#endif
