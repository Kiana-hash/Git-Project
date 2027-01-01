#ifndef WORKSPACE_SERVICE_H
#define WORKSPACE_SERVICE_H

#include <string>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Repository.h"
#include "../Algorithms/Hasher.h"
#include "../Algorithms/MerkleTree.h"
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

    static const int BLOCK_SIZE = 64;      

    bool isWholeProject(const std::string& path) const
    {
        return path == "." || path == "./" || path == ".\\";
    }

    bool isInside(const std::string& file, const std::string& folder) const
    {
        return file == folder || file.find(folder + "/") == 0;
    }

    bool isStagedAsDeleted(const StagingArea& staging, const std::string& path) const
    {
        return staging.contains(path) && staging.get(path).getType() == ChangeType::DELETED;
    }

    AVLTree<std::string, bool> toTree(const MyArrayList<std::string>& paths) const
    {
        AVLTree<std::string, bool> tree;
        for (int i = 0; i < paths.size(); i++)
        {
            tree.put(paths.get(i), true);
        }
        return tree;
    }

    MyArrayList<std::string> getTrackedFiles(const Commit& last, const StagingArea& staging) const
    {
        AVLTree<std::string, bool> tracked;

        MyArrayList<TrackedFile> committed = last.getFileList();
        for (int i = 0; i < committed.size(); i++)
        {
            tracked.put(committed.get(i).getPath(), true);
        }

        MyArrayList<StagedEntry> entries = staging.getEntries();
        for (int i = 0; i < entries.size(); i++)
        {
            if (entries.get(i).getType() == ChangeType::DELETED)
            {
                tracked.remove(entries.get(i).getPath());
            }
            else
            {
                tracked.put(entries.get(i).getPath(), true);
            }
        }
        return tracked.keys();
    }

    std::string getOldHash(const std::string& path, const Commit& last, const StagingArea& staging) const
    {
        if (staging.contains(path))
        {
            return staging.get(path).getHash();
        }
        if (last.hasFile(path))
        {
            return last.getFile(path).getHash();
        }
        return "";
    }

    void stageFile(const std::string& path, const Commit& last, StagingArea& staging)
    {
        std::string content = storage->readWorkingFile(path);
        std::string hash = hasher.hashBlob(content);

        ChangeType type = ChangeType::ADDED;
        if (last.hasFile(path))
        {
            if (last.getFile(path).getHash() == hash)
            {
                staging.unstage(path);      
                storage->deleteStagedFile(path);
                return;
            }
            type = ChangeType::MODIFIED;
        }

        staging.stage(StagedEntry(path, type, hash));
        storage->saveStagedFile(path, content);
    }

    void stageDeletion(const std::string& path, const Commit& last, StagingArea& staging)
    {
        storage->deleteStagedFile(path);

        if (last.hasFile(path))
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

    
    bool isClean() const
    {
        if (!storage->loadStagingArea().isEmpty())
        {
            return false;                      
        }

        Commit last = repository->getLastCommit();
        MyArrayList<std::string> workingFiles = storage->listWorkingFiles();

        for (int i = 0; i < workingFiles.size(); i++)
        {
            const std::string& path = workingFiles.get(i);
            if (!last.hasFile(path))
            {
                return false;                 
            }
            if (hasher.hashBlob(storage->readWorkingFile(path)) != last.getFile(path).getHash())
            {
                return false;                 
            }
        }

        return workingFiles.size() == last.getFileCount();
    }

    void stagePath(const std::string& path)
    {
        Commit last = repository->getLastCommit();
        StagingArea staging = storage->loadStagingArea();

        if (storage->workingFileExists(path))
        {
            stageFile(path, last, staging);
        }
        else
        {
            stageDeletion(path, last, staging);
        }
        storage->saveStagingArea(staging);
    }

    void switchFiles(const std::string& oldId, const std::string& newId)
    {
        MyArrayList<TrackedFile> newFiles;
        if (newId != "")
        {
            newFiles = repository->getCommit(newId).getFileList();
        }
        MyArrayList<std::string> contents;
        for (int i = 0; i < newFiles.size(); i++)
        {
            contents.add(storage->readCommittedFile(newId, newFiles.get(i).getPath()));
        }

        if (oldId != "")
        {
            MyArrayList<TrackedFile> oldFiles = repository->getCommit(oldId).getFileList();
            for (int i = 0; i < oldFiles.size(); i++)
            {
                storage->deleteWorkingFile(oldFiles.get(i).getPath());
            }
        }

        for (int i = 0; i < newFiles.size(); i++)
        {
            storage->writeWorkingFile(newFiles.get(i).getPath(), contents.get(i));
        }
    }

    void stageDifference(const std::string& oldId, const std::string& targetId)
    {
        Commit old = repository->getCommit(oldId);
        Commit target = repository->getCommit(targetId);
        StagingArea staging = storage->loadStagingArea();

        AVLTree<std::string, std::string> next;
        MyArrayList<TrackedFile> oldFiles = old.getFileList();
        for (int i = 0; i < oldFiles.size(); i++)
        {
            next.put(oldFiles.get(i).getPath(), oldFiles.get(i).getHash());
        }
        MyArrayList<StagedEntry> entries = staging.getEntries();
        for (int i = 0; i < entries.size(); i++)
        {
            if (entries.get(i).getType() == ChangeType::DELETED)
            {
                next.remove(entries.get(i).getPath());
            }
            else
            {
                next.put(entries.get(i).getPath(), entries.get(i).getHash());
            }
        }

        StagingArea newStaging;
        MyArrayList<std::string> paths;
        MyArrayList<std::string> contents;

        MyArrayList<std::string> nextPaths = next.keys();
        for (int i = 0; i < nextPaths.size(); i++)
        {
            const std::string& path = nextPaths.get(i);
            std::string hash = next.get(path);

            ChangeType type = ChangeType::ADDED;
            if (target.hasFile(path))
            {
                if (target.getFile(path).getHash() == hash)
                {
                    continue;                          
                }
                type = ChangeType::MODIFIED;
            }
  
            if (staging.contains(path))
            {
                contents.add(storage->readStagedFile(path));
            }
            else
            {
                contents.add(storage->readCommittedFile(oldId, path));
            }
            paths.add(path);
            newStaging.stage(StagedEntry(path, type, hash));
        }

        MyArrayList<TrackedFile> targetFiles = target.getFileList();
        for (int i = 0; i < targetFiles.size(); i++)
        {
            if (!next.containsKey(targetFiles.get(i).getPath()))
            {
                newStaging.stage(StagedEntry(targetFiles.get(i).getPath(), ChangeType::DELETED, ""));
            }
        }

        storage->clearStaging();
        for (int i = 0; i < paths.size(); i++)
        {
            storage->saveStagedFile(paths.get(i), contents.get(i));
        }
        storage->saveStagingArea(newStaging);
    }

    void resetFiles(const std::string& oldId, const std::string& targetId)
    {
        Commit old = repository->getCommit(oldId);
        Commit target = repository->getCommit(targetId);
        StagingArea staging = storage->loadStagingArea();

        MyArrayList<std::string> tracked = getTrackedFiles(old, staging);
        AVLTree<std::string, bool> trackedTree = toTree(tracked);
        MyArrayList<TrackedFile> targetFiles = target.getFileList();

        MyArrayList<std::string> workingFiles = storage->listWorkingFiles();
        for (int i = 0; i < workingFiles.size(); i++)
        {
            const std::string& file = workingFiles.get(i);
            if (trackedTree.containsKey(file))
            {
                continue;
            }
            for (int j = 0; j < targetFiles.size(); j++)
            {
                const std::string& path = targetFiles.get(j).getPath();
                if (file != path && (isInside(file, path) || isInside(path, file)))
                {
                    throw ValidationException("Cannot reset: the untracked file " + file
                                              + " is in the way. Move or delete it first");
                }
            }
        }

        MyArrayList<std::string> contents;
        for (int i = 0; i < targetFiles.size(); i++)
        {
            contents.add(storage->readCommittedFile(targetId, targetFiles.get(i).getPath()));
        }

        for (int i = 0; i < tracked.size(); i++)
        {
            if (storage->workingFileExists(tracked.get(i)))
            {
                storage->deleteWorkingFile(tracked.get(i));
            }
        }
        for (int i = 0; i < targetFiles.size(); i++)
        {
            storage->writeWorkingFile(targetFiles.get(i).getPath(), contents.get(i));
        }
        storage->clearStaging();
    }

    std::string add(const std::string& pathArgument)
    {
        repository->requireInitialized();

        bool wholeProject = isWholeProject(pathArgument);
        std::string target = "";
        if (!wholeProject)
        {
            target = storage->normalizePath(pathArgument);
        }

        Commit last = repository->getLastCommit();
        StagingArea staging = storage->loadStagingArea();
        AVLTree<std::string, bool> workingTree = toTree(storage->listWorkingFiles());
        int matches = 0;

        MyArrayList<std::string> tracked = getTrackedFiles(last, staging);
        for (int i = 0; i < tracked.size(); i++)
        {
            const std::string& file = tracked.get(i);
            bool selected = wholeProject || isInside(file, target) || isInside(target, file);

            if (selected && !workingTree.containsKey(file))
            {
                stageDeletion(file, last, staging);
                matches++;
            }
        }

        MyArrayList<std::string> workingFiles = workingTree.keys();
        for (int i = 0; i < workingFiles.size(); i++)
        {
            const std::string& file = workingFiles.get(i);
            if (wholeProject || isInside(file, target))
            {
                stageFile(file, last, staging);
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

        Commit last = repository->getLastCommit();
        StagingArea staging = storage->loadStagingArea();

        bool known = last.hasFile(path) || staging.contains(path);
        if (!known || isStagedAsDeleted(staging, path))
        {
            throw NotFoundException("The file is not tracked: " + path);
        }

        stageDeletion(path, last, staging);

        if (storage->workingFileExists(path))
        {
            storage->deleteWorkingFile(path);
        }
        storage->saveStagingArea(staging);
        return "";
    }

    std::string restore(const std::string& pathArgument)
    {
        repository->requireInitialized();
        std::string path = storage->normalizePath(pathArgument);

        Commit last = repository->getLastCommit();
        StagingArea staging = storage->loadStagingArea();

        if (isStagedAsDeleted(staging, path))
        {
            throw ValidationException("The deletion is staged: run git restore --staged " + path + " first");
        }

        std::string content;
        if (staging.contains(path))            
        {
            content = storage->readStagedFile(path);
        }
        else if (last.hasFile(path))           
        {
            content = storage->readCommittedFile(last.getHash(), path);
        }
        else
        {
            throw NotFoundException("The file is not tracked: " + path);
        }

        storage->writeWorkingFile(path, content);
        return "";
    }

    std::string unstage(const std::string& pathArgument)
    {
        repository->requireInitialized();
        std::string path = storage->normalizePath(pathArgument);

        StagingArea staging = storage->loadStagingArea();
        if (!staging.unstage(path))             
        {
            throw NotFoundException("The file is not staged: " + path);
        }

        storage->deleteStagedFile(path);
        storage->saveStagingArea(staging);
        return "";
    }

    std::string listFiles()
    {
        repository->requireInitialized();

        Commit last = repository->getLastCommit();
        StagingArea staging = storage->loadStagingArea();
        MyArrayList<std::string> tracked = getTrackedFiles(last, staging);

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

    std::string blocks(const std::string& pathArgument)
    {
        repository->requireInitialized();
        std::string path = storage->normalizePath(pathArgument);

        if (!storage->workingFileExists(path))
        {
            throw NotFoundException("No file is called: " + pathArgument);
        }

        MerkleTree newTree;
        newTree.build(storage->readWorkingFile(path), BLOCK_SIZE);

        MerkleTree oldTree;                          
        Commit last = repository->getLastCommit();
        bool inLastCommit = last.hasFile(path);
        if (inLastCommit)
        {
            oldTree.build(storage->readCommittedFile(last.getHash(), path), BLOCK_SIZE);
        }

        std::string text = "File: " + path;
        text += "\nBlock size: " + std::to_string(BLOCK_SIZE) + " bytes";
        text += "\nBlocks: " + std::to_string(newTree.getBlockCount());
        text += "\nRoot hash: " + newTree.getRootHash();

        if (!inLastCommit)
        {
            text += "\nNot in the last commit: all blocks are new";
        }

        MyArrayList<int> changed = newTree.findChangedBlocks(oldTree);
        text += "\nChanged blocks:";
        if (changed.isEmpty())
        {
            text += " none";
        }
        for (int i = 0; i < changed.size(); i++)
        {
            text += " " + std::to_string(changed.get(i));
        }

        if (oldTree.getBlockCount() > newTree.getBlockCount())
        {
            text += "\nRemoved blocks:";
            for (int i = newTree.getBlockCount() + 1; i <= oldTree.getBlockCount(); i++)
            {
                text += " " + std::to_string(i);
            }
        }
        return text;
    }

    std::string status()
    {
        repository->requireInitialized();

        Commit last = repository->getLastCommit();
        StagingArea staging = storage->loadStagingArea();
        AVLTree<std::string, bool> workingTree = toTree(storage->listWorkingFiles());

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
        MyArrayList<std::string> workingFiles = workingTree.keys();
        for (int i = 0; i < workingFiles.size(); i++)
        {
            const std::string& path = workingFiles.get(i);
            std::string oldHash = getOldHash(path, last, staging);

            if (oldHash == "")
            {
                untrackedLines.add(path);
            }
            else if (hasher.hashBlob(storage->readWorkingFile(path)) != oldHash)
            {
                modifiedLines.add(path);
            }
        }

        MyArrayList<std::string> deletedLines;
        MyArrayList<std::string> tracked = getTrackedFiles(last, staging);
        for (int i = 0; i < tracked.size(); i++)
        {
            if (!workingTree.containsKey(tracked.get(i)))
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
