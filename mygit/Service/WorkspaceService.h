#ifndef WORKSPACE_SERVICE_H
#define WORKSPACE_SERVICE_H

#include <string>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Repository.h"
#include "../Algorithms/Hasher.h"
#include "../Core/Commit.h"
#include "../Core/StagingArea.h"
#include "../Core/StagedEntry.h"
#include "../Core/ChangeType.h"
#include "../DataStructures/AVLTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"


class WorkspaceService
{
private:
    IRepositoryStorage* storage;       
    Repository* repository;            
    Hasher hasher;

    bool isWholeProject(const std::string& path) const
    {
        return path == "." || path == "./" || path == ".\\";
    }

    bool startsWith(const std::string& text, const std::string& start) const
    {
        return text.substr(0, (int)start.size()) == start;
    }

    bool isInside(const std::string& file, const std::string& folder) const
    {
        return file == folder || startsWith(file, folder + "/");
    }

    bool isStagedAsDeleted(const StagingArea& staging, const std::string& path) const
    {
        return staging.contains(path) && staging.get(path).getType() == ChangeType::DELETED;
    }

    AVLTree<std::string, bool> toSet(const MyArrayList<std::string>& paths) const
    {
        AVLTree<std::string, bool> set;
        for (int i = 0; i < paths.size(); i++)
        {
            set.put(paths.get(i), true);
        }
        return set;
    }

    AVLTree<std::string, bool> trackedPaths(const Commit& last, bool hasLast, const StagingArea& staging) const
    {
        AVLTree<std::string, bool> tracked;

        if (hasLast)
        {
            MyArrayList<TrackedFile> committed = last.getFileList();
            for (int i = 0; i < committed.size(); i++)
            {
                const std::string& path = committed.get(i).getPath();
                if (!isStagedAsDeleted(staging, path))
                {
                    tracked.put(path, true);
                }
            }
        }

        MyArrayList<StagedEntry> entries = staging.getEntries();
        for (int i = 0; i < entries.size(); i++)
        {
            if (entries.get(i).getType() != ChangeType::DELETED)
            {
                tracked.put(entries.get(i).getPath(), true);
            }
        }
        return tracked;
    }

    void stageFile(const std::string& path, const Commit& last, bool hasLast, StagingArea& staging)
    {
        std::string content = storage->readWorkingFile(path);
        std::string hash = hasher.hashBlob(content);

        bool inLastCommit = hasLast && last.hasFile(path);

        if (inLastCommit && last.getFile(path).getHash() == hash)
        {
            staging.unstage(path);         
            return;
        }

        ChangeType type = ChangeType::ADDED;
        if (inLastCommit)
        {
            type = ChangeType::MODIFIED;
        }
        staging.stage(StagedEntry(path, type, hash));
        storage->saveStagedFile(path, content);
    }

    void stageDeletion(const std::string& path, const Commit& last, bool hasLast, StagingArea& staging)
    {
        if (hasLast && last.hasFile(path))
        {
            staging.stage(StagedEntry(path, ChangeType::DELETED, ""));
        }
        else
        {
            staging.unstage(path);   
        }       
    }

    void addSection(std::string& text, const std::string& title, const MyArrayList<std::string>& lines) const
    {
        if (lines.isEmpty())
        {
            return;
        }
        text += "\n" + title + ":";
        for (int i = 0; i < lines.size(); i++)
        {
            text += "\n    " + lines.get(i);
        }
    }

    std::string typeLabel(ChangeType type) const
    {
        if (type == ChangeType::ADDED)
        {
            return "new";
        }
        if (type == ChangeType::MODIFIED)
        {
            return "modified";
        }
        return "deleted";
    }

public:
    WorkspaceService(IRepositoryStorage* repositoryStorage, Repository* repositoryInMemory)
    {
        storage = repositoryStorage;
        repository = repositoryInMemory;
    }

    std::string add(const std::string& pathArgument)
    {
        repository->requireInitialized();

        bool wholeProject = isWholeProject(pathArgument);
        std::string folder = "";
        if (!wholeProject)
        {
            folder = storage->normalizePath(pathArgument);     
        }

        bool hasLast = repository->hasHeadCommit();
        Commit last;
        if (hasLast)
        {
            last = repository->getHeadCommit();      
        }
        StagingArea staging = storage->loadStagingArea();
        MyArrayList<std::string> workingFiles = storage->listWorkingFiles();
        AVLTree<std::string, bool> workingSet = toSet(workingFiles);

        int matches = 0;

        MyArrayList<std::string> sortedWorking = workingSet.keys();
        for (int i = 0; i < sortedWorking.size(); i++)
        {
            const std::string& file = sortedWorking.get(i);
            if (wholeProject || isInside(file, folder))
            {
                stageFile(file, last, hasLast, staging);
                matches++;
            }
        }

        MyArrayList<std::string> tracked = trackedPaths(last, hasLast, staging).keys();
        for (int i = 0; i < tracked.size(); i++)
        {
            const std::string& file = tracked.get(i);
            if ((wholeProject || isInside(file, folder)) && !workingSet.containsKey(file))
            {
                stageDeletion(file, last, hasLast, staging);
                matches++;
            }
        }

        if (matches == 0 && !wholeProject)
        {
            throw NotFoundException("No file or folder matches: " + pathArgument);
        }

        storage->saveStagingArea(staging);
        return "";
    }

    std::string removeFile(const std::string& pathArgument)
    {
        repository->requireInitialized();
        std::string path = storage->normalizePath(pathArgument);

        bool hasLast = repository->hasHeadCommit();
        Commit last;
        if (hasLast)
        {
            last = repository->getHeadCommit();        
        }
        StagingArea staging = storage->loadStagingArea();

        bool inLastCommit = hasLast && last.hasFile(path);
        bool stagedAsDeleted = isStagedAsDeleted(staging, path);
        bool stagedAsNewOrChanged = staging.contains(path) && !stagedAsDeleted;

        bool tracked = (inLastCommit && !stagedAsDeleted) || stagedAsNewOrChanged;
        if (!tracked)
        {
            throw NotFoundException("The file is not tracked: " + path);
        }

        if (inLastCommit)
        {
            staging.stage(StagedEntry(path, ChangeType::DELETED, ""));
        }
        else
        {
            staging.unstage(path);      
        }

        if (storage->workingFileExists(path))
        {
            storage->deleteWorkingFile(path);
        }
        storage->saveStagingArea(staging);
        return "";
    }

    std::string listFiles()
    {
        repository->requireInitialized();

        bool hasLast = repository->hasHeadCommit();
        Commit last;
        if (hasLast)
        {
            last = repository->getHeadCommit();         
        }
        StagingArea staging = storage->loadStagingArea();

        MyArrayList<std::string> tracked = trackedPaths(last, hasLast, staging).keys();
        std::string text = "";
        for (int i = 0; i < tracked.size(); i++)
        {
            if (i > 0)
            {
                text += "\n";
            }
            text += tracked.get(i);
        }
        return text;
    }

    std::string status()
    {
        repository->requireInitialized();

        bool hasLast = repository->hasHeadCommit();
        Commit last;
        if (hasLast)
        {
            last = repository->getHeadCommit();     
        }
        StagingArea staging = storage->loadStagingArea();
        AVLTree<std::string, bool> workingSet = toSet(storage->listWorkingFiles());

        std::string text = "";
        if (repository->isHeadDetached())
        {
            text = "HEAD detached at " + repository->getHead();
        }
        else
        {
            text = "On branch " + repository->getCurrentBranchName();
        }
        if (storage->loadMergeState() != "")
        {
            text += "\nMerge in progress";
        }

        MyArrayList<std::string> stagedLines;
        MyArrayList<StagedEntry> entries = staging.getEntries();
        for (int i = 0; i < entries.size(); i++)
        {
            stagedLines.add(typeLabel(entries.get(i).getType()) + ": " + entries.get(i).getPath());
        }

        MyArrayList<std::string> modifiedLines;
        MyArrayList<std::string> untrackedLines;
        MyArrayList<std::string> workingFiles = workingSet.keys();
        for (int i = 0; i < workingFiles.size(); i++)
        {
            const std::string& path = workingFiles.get(i);

            bool hasReference = false;
            std::string referenceHash = "";
            if (staging.contains(path))
            {
                if (staging.get(path).getType() != ChangeType::DELETED)
                {
                    hasReference = true;
                    referenceHash = staging.get(path).getHash();
                }
            }
            else if (hasLast && last.hasFile(path))
            {
                hasReference = true;
                referenceHash = last.getFile(path).getHash();
            }

            if (!hasReference)
            {
                untrackedLines.add(path);   
            }
            else if (hasher.hashBlob(storage->readWorkingFile(path)) != referenceHash)
            {
                modifiedLines.add(path);
            }
        }

        MyArrayList<std::string> deletedLines;
        MyArrayList<std::string> tracked = trackedPaths(last, hasLast, staging).keys();
        for (int i = 0; i < tracked.size(); i++)
        {
            if (!workingSet.containsKey(tracked.get(i)))
            {
                deletedLines.add(tracked.get(i));
            }
        }

        addSection(text, "Staged", stagedLines);
        addSection(text, "Modified", modifiedLines);
        addSection(text, "Deleted", deletedLines);
        addSection(text, "Untracked", untrackedLines);
        return text;
    }
};

#endif
