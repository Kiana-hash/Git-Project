#ifndef I_REPOSITORY_STORAGE_H
#define I_REPOSITORY_STORAGE_H

#include <string>
#include "../Core/Config.h"
#include "../Core/Repository.h"
#include "../Core/Branch.h"
#include "../Core/Commit.h"
#include "../Core/RefTable.h"
#include "../Core/StagingArea.h"
#include "../Core/PullRequest.h"
#include "../DataStructures/BranchTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../DataStructures/MyStack.h"

class IRepositoryStorage
{
public:
    virtual ~IRepositoryStorage()
    {
    }

    virtual bool isInitialized() const = 0;
    virtual void loadRepository(Repository& repository) const = 0;
    virtual void setRoot(const std::string& folder) = 0;
    virtual std::string getRoot() const = 0;
    virtual std::string resolvePath(const std::string& path) const = 0;
    virtual bool isFreeFolder() const = 0;
    virtual void copyCommit(const std::string& id, const std::string& otherRoot) = 0;
    virtual void initialize() = 0;                
    virtual std::string getPath() const = 0;         

    virtual std::string readHead() const = 0;          
    virtual void writeHead(const std::string& head) = 0;

    virtual void saveConfig(const Config& config) = 0;
    virtual Config loadConfig() const = 0;

    virtual void saveBranch(const Branch& branch) = 0;
    virtual Branch loadBranch(const std::string& name) const = 0;
    virtual void saveRef(const std::string& branch, const std::string& commitId) = 0;
    virtual std::string loadRef(const std::string& branch) const = 0;
    virtual RefTable loadRefs() const = 0;
    virtual BranchTree loadBranchTree() const = 0;

    virtual void savePullRequest(const PullRequest& request) = 0;
    virtual MyArrayList<PullRequest> loadPullRequests() const = 0;
    virtual void saveMergeState(const std::string& content) = 0;
    virtual std::string loadMergeState() const = 0;     
    virtual void clearMergeState() = 0;

    virtual void pushUndo(const std::string& branch, const std::string& commitId) = 0;
    virtual MyStack<std::string> loadUndoStack() const = 0;
    virtual void saveUndoStack(const MyStack<std::string>& stack) = 0;

    virtual void saveStagingArea(const StagingArea& staging) = 0;
    virtual StagingArea loadStagingArea() const = 0;
    virtual void saveStagedFile(const std::string& path, const std::string& content) = 0;
    virtual std::string readStagedFile(const std::string& path) const = 0;
    virtual void deleteStagedFile(const std::string& path) = 0;
    virtual void clearStaging() = 0;

    virtual void saveCommit(const Commit& commit) = 0;
    virtual Commit loadCommit(const std::string& id) const = 0;
    virtual std::string readCommittedFile(const std::string& commitId, const std::string& path) const = 0;

    virtual std::string normalizePath(const std::string& path) const = 0;
    virtual bool workingFileExists(const std::string& path) const = 0;
    virtual std::string readWorkingFile(const std::string& path) const = 0;
    virtual void writeWorkingFile(const std::string& path, const std::string& content) = 0;
    virtual void deleteWorkingFile(const std::string& path) = 0;  
    virtual MyArrayList<std::string> listWorkingFiles() const = 0;
};

#endif
