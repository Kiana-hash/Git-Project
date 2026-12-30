#ifndef MERGE_SERVICE_H
#define MERGE_SERVICE_H

#include <string>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Repository.h"
#include "../Core/Commit.h"
#include "../Core/TrackedFile.h"
#include "../Core/StagingArea.h"
#include "../Core/StagedEntry.h"
#include "../Core/ChangeType.h"
#include "../Core/Config.h"
#include "../Core/Conflict.h"
#include "../Core/MergeState.h"
#include "../Algorithms/DiffEngine.h"
#include "../DataStructures/AVLTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../DataStructures/MyHashMap.h"
#include "../Exceptions/VcsException.h"
#include "WorkspaceService.h"
#include "CommitService.h"

class MergeService
{
private:
    IRepositoryStorage* storage;
    Repository* repository;
    WorkspaceService* workspace;
    CommitService* commitService;
    DiffEngine diffEngine;

    struct Change
    {
        std::string path;
        ChangeType type = ChangeType::ADDED;
        std::string baseHash;      
        std::string sourceHash;    
    };

    std::string hashOf(const Commit& commit, const std::string& path) const
    {
        if (!commit.hasFile(path))
        {
            return "";
        }
        return commit.getFile(path).getHash();
    }

    std::string findBase(const std::string& targetId, const std::string& sourceId) const
    {
        MyHashMap<std::string, bool> targetHistory;
        std::string id = targetId;
        while (id != "")
        {
            targetHistory.put(id, true);
            id = repository->getCommit(id).getParentHash();
        }

        id = sourceId;
        while (id != "" && !targetHistory.containsKey(id))
        {
            id = repository->getCommit(id).getParentHash();
        }
        return id;
    }

    MyArrayList<Change> findSourceChanges(const Commit& base, const Commit& source) const
    {
        MyArrayList<Change> changes;

        MyArrayList<TrackedFile> sourceFiles = source.getFileList();
        for (int i = 0; i < sourceFiles.size(); i++)
        {
            Change change;
            change.path = sourceFiles.get(i).getPath();
            change.baseHash = hashOf(base, change.path);
            change.sourceHash = sourceFiles.get(i).getHash();

            if (change.baseHash == "")
            {
                change.type = ChangeType::ADDED;
                changes.add(change);
            }
            else if (change.baseHash != change.sourceHash)
            {
                change.type = ChangeType::MODIFIED;
                changes.add(change);
            }
        }

        MyArrayList<TrackedFile> baseFiles = base.getFileList();
        for (int i = 0; i < baseFiles.size(); i++)
        {
            if (!source.hasFile(baseFiles.get(i).getPath()))
            {
                Change change;
                change.path = baseFiles.get(i).getPath();
                change.type = ChangeType::DELETED;
                change.baseHash = baseFiles.get(i).getHash();
                change.sourceHash = "";
                changes.add(change);
            }
        }
        return changes;
    }

    void checkFileFolderClash(const Commit& target, const MyArrayList<Change>& changes,
                              const MyArrayList<Conflict>& conflicts) const
    {
        AVLTree<std::string, bool> result;

        MyArrayList<TrackedFile> targetFiles = target.getFileList();
        for (int i = 0; i < targetFiles.size(); i++)
        {
            result.put(targetFiles.get(i).getPath(), true);
        }
        for (int i = 0; i < changes.size(); i++)
        {
            if (changes.get(i).type == ChangeType::DELETED)
            {
                result.remove(changes.get(i).path);
            }
            else
            {
                result.put(changes.get(i).path, true);
            }
        }
        for (int i = 0; i < conflicts.size(); i++)
        {
            result.put(conflicts.get(i).getPath(), true);
        }

        MyArrayList<std::string> paths = result.keys();
        for (int i = 0; i < paths.size(); i++)
        {
            const std::string& path = paths.get(i);
            for (int j = 0; j < (int)path.size(); j++)
            {
                if (path[j] == '/' && result.containsKey(path.substr(0, j)))
                {
                    throw ValidationException("Cannot do this: " + path.substr(0, j)
                                              + " would have to be a file and a folder");
                }
            }
        }
    }

    void applyChanges(const std::string& sourceId, const MyArrayList<Change>& changes)
    {
        StagingArea staging = storage->loadStagingArea();

        for (int i = 0; i < changes.size(); i++)
        {
            const Change& change = changes.get(i);
            if (change.type == ChangeType::DELETED)
            {
                storage->deleteWorkingFile(change.path);
                staging.stage(StagedEntry(change.path, ChangeType::DELETED, ""));
            }
        }

        for (int i = 0; i < changes.size(); i++)
        {
            const Change& change = changes.get(i);
            if (change.type != ChangeType::DELETED)
            {
                std::string content = storage->readCommittedFile(sourceId, change.path);
                storage->writeWorkingFile(change.path, content);
                storage->saveStagedFile(change.path, content); 
                staging.stage(StagedEntry(change.path, change.type, change.sourceHash));
            }
        }

        storage->saveStagingArea(staging);
    }

    void writeConflictFiles(const std::string& targetId, const std::string& sourceId,
                            const MyArrayList<Conflict>& conflicts)
    {
        for (int i = 0; i < conflicts.size(); i++)
        {
            const Conflict& conflict = conflicts.get(i);

            std::string ours = "";       
            if (!conflict.isDeletedInOurs())
            {
                ours = storage->readCommittedFile(targetId, conflict.getPath());
            }

            std::string theirs = "";      
            if (!conflict.isDeletedInTheirs())
            {
                theirs = storage->readCommittedFile(sourceId, conflict.getPath());
            }

            storage->writeWorkingFile(conflict.getPath(), diffEngine.buildConflictText(ours, theirs));
        }
    }

    bool isInHistory(const std::string& headId, const std::string& wantedId) const
    {
        std::string id = headId;
        while (id != "")
        {
            if (id == wantedId)
            {
                return true;
            }
            id = repository->getCommit(id).getParentHash();
        }
        return false;
    }

public:
    MergeService(IRepositoryStorage* repositoryStorage, Repository* repositoryInMemory,
                 WorkspaceService* workspaceService, CommitService* commits)
    {
        storage = repositoryStorage;
        repository = repositoryInMemory;
        workspace = workspaceService;
        commitService = commits;
    }

    std::string merge(const std::string& sourceBranch)
    {
        repository->requireInitialized();

        if (!repository->hasHeadCommit())
        {
            throw ValidationException("Cannot merge before the first commit");
        }
        if (repository->isHeadDetached())
        {
            throw DetachedHeadException("HEAD is detached: checkout a branch first");
        }
        std::string mergeState = storage->loadMergeState();
        if (mergeState != "")
        {
            throw MergeInProgressException(MergeState::inProgressMessage(mergeState));
        }

        std::string targetBranch = repository->getCurrentBranchName();
        if (sourceBranch == targetBranch)
        {
            throw ValidationException("Cannot merge a branch into itself");
        }
        if (!repository->getRefTable().hasRef(sourceBranch))
        {
            throw NotFoundException("No branch is called: " + sourceBranch);
        }
        if (!storage->loadConfig().isRegistered())
        {
            throw NotRegisteredException("No author is set. Run \"git register <name> <email>\" first");
        }
        if (!workspace->isClean())
        {
            throw ValidationException("You have uncommitted changes or untracked files (see git status)");
        }

        std::string targetId = repository->getHeadCommitId();
        std::string sourceId = repository->getRefTable().getRef(sourceBranch);
        std::string baseId = findBase(targetId, sourceId);

        if (baseId.empty())
        {
             throw ValidationException( "Cannot merge: no common ancestor was found" );
        }

        if (baseId == sourceId)
        {
            return "Already up to date";
        }

        Commit base = repository->getCommit(baseId);
        Commit source = repository->getCommit(sourceId);
        Commit target = repository->getCommit(targetId);

        MyArrayList<Change> sourceChanges = findSourceChanges(base, source);
        MyArrayList<Change> changes;          
        MyArrayList<Conflict> conflicts;

        for (int i = 0; i < sourceChanges.size(); i++)
        {
            const Change& change = sourceChanges.get(i);
            std::string targetHash = hashOf(target, change.path);

            if (targetHash == change.baseHash)     
            {
                changes.add(change);
            }
            else if (targetHash != change.sourceHash)  
            {
                conflicts.add(Conflict(change.path, targetHash, change.sourceHash));
            }
        }

        checkFileFolderClash(target, changes, conflicts);

        if (!conflicts.isEmpty())
        {
            MergeState state(sourceBranch, baseId, sourceId);
            std::string output = "";
            for (int i = 0; i < conflicts.size(); i++)
            {
                state.addConflict(conflicts.get(i));
                output += "CONFLICT: " + conflicts.get(i).getPath() + "\n";
            }
            storage->saveMergeState(state.toText());

            applyChanges(sourceId, changes);             
            writeConflictFiles(targetId, sourceId, conflicts);
            return output + "Merge stopped; resolve conflicts with \"git conflict resolve\"";
        }

        applyChanges(sourceId, changes);
        return commitService->saveNewCommit("Merge branch '" + sourceBranch + "' into '" + targetBranch + "'");
    }

    std::string revert(const std::string& commitId)
    {
        repository->requireInitialized();

        if (!repository->hasHeadCommit())
        {
            throw ValidationException("Cannot revert before the first commit");
        }
        if (repository->isHeadDetached())
        {
            throw DetachedHeadException("HEAD is detached: checkout a branch first");
        }
        std::string mergeState = storage->loadMergeState();
        if (mergeState != "")
        {
            throw MergeInProgressException(MergeState::inProgressMessage(mergeState));
        }

        Commit commit = repository->getCommit(commitId);   
        std::string headId = repository->getHeadCommitId();

        if (!isInHistory(headId, commitId))
        {
            throw ValidationException("That commit is not in the history of this branch");
        }
        if (!storage->loadConfig().isRegistered())
        {
            throw NotRegisteredException("No author is set. Run \"git register <name> <email>\" first");
        }
        if (!workspace->isClean())
        {
            throw ValidationException("You have uncommitted changes or untracked files (see git status)");
        }

        std::string parentId = commit.getParentHash();
        Commit parent;                                 
        if (!commit.isFirstCommit())
        {
            parent = repository->getCommit(parentId);
        }
        Commit head = repository->getCommit(headId);
        MyArrayList<Change> changes = findSourceChanges(commit, parent);

        for (int i = 0; i < changes.size(); i++)
        {
            const Change& change = changes.get(i);
            if (hashOf(head, change.path) != change.baseHash)
            {
                throw ValidationException("Cannot revert: " + change.path
                                          + " was changed again in a later commit");
            }
        }
        checkFileFolderClash(head, changes, MyArrayList<Conflict>());

        applyChanges(parentId, changes);
        return commitService->saveNewCommit("Revert \"" + commit.getMessage() + "\"");
    }

    std::string resolveConflict(const std::string& pathArgument, const std::string& option)
    {
        repository->requireInitialized();

        std::string mergeState = storage->loadMergeState();
        if (mergeState == "")
        {
            throw ValidationException("There is no merge in progress");
        }
        if (option != "ours" && option != "theirs" && option != "manual")
        {
            throw ValidationException("Use ours, theirs or manual after --use");
        }

        MergeState state = MergeState::fromText(mergeState);
        std::string path = storage->normalizePath(pathArgument);

        int index = state.findConflict(path);
        if (index == -1)
        {
            throw NotFoundException("This file has no conflict: " + path);
        }
        Conflict conflict = state.getConflicts().get(index);

        if (option == "manual")
        {
            if (storage->workingFileExists(path)
                && diffEngine.hasConflictMarkers(storage->readWorkingFile(path)))
            {
                throw ValidationException("The file still has conflict markers: " + path);
            }
        }
        else
        {
            std::string commitId = repository->getHeadCommitId();    
            bool deleted = conflict.isDeletedInOurs();
            if (option == "theirs")
            {
                commitId = state.getSourceId();
                deleted = conflict.isDeletedInTheirs();
            }

            if (!deleted)
            {
                storage->writeWorkingFile(path, storage->readCommittedFile(commitId, path));
            }
            else if (storage->workingFileExists(path))
            {
                storage->deleteWorkingFile(path);
            }
        }

        workspace->stagePath(path);
        std::string output = "Resolved " + path;

        state.removeConflict(index);
        if (!state.getConflicts().isEmpty())
        {
            storage->saveMergeState(state.toText());
            return output;
        }

        std::string message = "Merge branch '" + state.getSourceBranch() + "' into '"
                              + repository->getCurrentBranchName() + "'";
        output += "\n" + commitService->saveNewCommit(message);
        storage->clearMergeState();
        return output;
    }

    std::string abortMerge()
    {
        repository->requireInitialized();

        std::string mergeState = storage->loadMergeState();
        if (mergeState == "")
        {
            throw ValidationException("There is no merge to abort");
        }

        MergeState state = MergeState::fromText(mergeState);
        std::string headId = repository->getHeadCommitId();
        Commit head = repository->getCommit(headId);
        Commit base = repository->getCommit(state.getBaseId());
        Commit source = repository->getCommit(state.getSourceId());

        MyArrayList<Change> changes = findSourceChanges(base, source);
        for (int i = 0; i < changes.size(); i++)
        {
            const std::string& path = changes.get(i).path;
            if (!head.hasFile(path) && storage->workingFileExists(path))
            {
                storage->deleteWorkingFile(path);
            }
        }

        MyArrayList<TrackedFile> files = head.getFileList();
        for (int i = 0; i < files.size(); i++)
        {
            const std::string& path = files.get(i).getPath();
            storage->writeWorkingFile(path, storage->readCommittedFile(headId, path));
        }

        storage->clearStaging();
        storage->clearMergeState();
        return "Merge aborted";
    }
};

#endif
