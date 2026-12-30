#ifndef REMOTE_SERVICE_H
#define REMOTE_SERVICE_H

#include <string>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Repository.h"
#include "../Core/Commit.h"
#include "../Core/TrackedFile.h"
#include "../Core/Branch.h"
#include "../Core/Config.h"
#include "../Core/MergeState.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class RemoteService
{
private:
    IRepositoryStorage* storage;      
    IRepositoryStorage* remote;       
    Repository* repository;

    void setRemoteBranch(Repository& remoteRepository, const std::string& name, const std::string& newId)
    {
        if (remoteRepository.getRefTable().hasRef(name))
        {
            remote->saveRef(name, newId);
            return;
        }

        Branch local = storage->loadBranch(name);
        if (local.getParentName() != "")
        {
            pushParent(remoteRepository, local.getParentName(), local.getForkCommitId());
        }
        remote->saveBranch(Branch(name, local.getParentName(), local.getForkCommitId(), newId));
    }

    void pushParent(Repository& remoteRepository, const std::string& name, const std::string& forkId)
    {
        if (remoteRepository.getRefTable().hasRef(name))
        {
            std::string remoteId = remoteRepository.getRefTable().getRef(name);
            if (remoteRepository.isInHistory(remoteId, forkId))
            {
                return;                        
            }
            if (!repository->isInHistory(forkId, remoteId))
            {
                throw ValidationException("Push rejected: pull the branch " + name + " first");
            }
        }
        setRemoteBranch(remoteRepository, name, forkId);
    }

public:
    RemoteService(IRepositoryStorage* repositoryStorage, IRepositoryStorage* remoteStorage,
                  Repository* repositoryInMemory)
    {
        storage = repositoryStorage;
        remote = remoteStorage;
        repository = repositoryInMemory;
    }

    std::string setRemote(const std::string& path)
    {
        repository->requireInitialized();
        if (path == "")
        {
            throw ValidationException("The remote path cannot be empty");
        }

        std::string fullPath = storage->resolvePath(path);
        if (fullPath == storage->getRoot())
        {
            throw ValidationException("The remote cannot be this folder");
        }

        Config config = storage->loadConfig();
        config.setRemotePath(fullPath);
        storage->saveConfig(config);
        return "Remote set to " + fullPath;
    }

    std::string push(const std::string& branch)
    {
        repository->requireInitialized();

        if (!repository->hasHeadCommit())
        {
            throw ValidationException("Cannot push before the first commit");
        }
        std::string mergeState = storage->loadMergeState();
        if (mergeState != "")
        {
            throw MergeInProgressException(MergeState::inProgressMessage(mergeState));
        }
        std::string localId = repository->getRefTable().getRef(branch); 
        Config config = storage->loadConfig();
        if (!config.hasRemote())
        {
            throw ValidationException("No remote is set. Run \"git remote <remote_path>\" first");
        }

        remote->setRoot(config.getRemotePath());
        if (!remote->isInitialized())
        {
            if (!remote->isFreeFolder())
            {
                throw ValidationException("The remote folder is not empty and is not a repository");
            }
            remote->initialize();
        }
        Repository remoteRepository;
        remote->loadRepository(remoteRepository);

        std::string remoteId = "";
        if (remoteRepository.getRefTable().hasRef(branch))
        {
            remoteId = remoteRepository.getRefTable().getRef(branch);
        }
        if (!repository->isInHistory(localId, remoteId))
        {
            throw ValidationException("Push rejected: the remote has newer commits. Pull first");
        }
        if (remoteId == localId)
        {
            return "Everything is up to date";
        }

        MyArrayList<std::string> missing;
        std::string id = localId;
        while (id != "" && !remoteRepository.hasCommit(id))
        {
            missing.add(id);
            id = repository->getCommit(id).getParentHash();
        }

        for (int i = missing.size() - 1; i >= 0; i--)
        {
            storage->copyCommit(missing.get(i), remote->getRoot());
        }
        setRemoteBranch(remoteRepository, branch, localId);

        return "Pushed " + branch + " (" + std::to_string(missing.size()) + " new commits)";
    }

    std::string clone(const std::string& sourcePath, const std::string& targetPath)
    {
        std::string sourceFolder = storage->resolvePath(sourcePath);
        std::string targetFolder = storage->resolvePath(targetPath);

        remote->setRoot(targetFolder);
        if (!remote->isFreeFolder())
        {
            throw ValidationException("The target folder must not exist or must be empty: " + targetFolder);
        }
        remote->setRoot(sourceFolder);
        if (!remote->isInitialized())
        {
            throw NotFoundException("There is no repository at: " + sourceFolder);
        }
        Repository source;
        remote->loadRepository(source);

        storage->setRoot(targetFolder);
        storage->initialize();

        MyArrayList<Commit> commits = source.getAllCommits();
        for (int i = 0; i < commits.size(); i++)
        {
            remote->copyCommit(commits.get(i).getHash(), storage->getRoot());
        }
        MyArrayList<std::string> branches = source.getBranchTree().getBranchNames();
        for (int i = 0; i < branches.size(); i++)
        {
            storage->saveBranch(remote->loadBranch(branches.get(i)));
        }

        Config config = storage->loadConfig();
        config.setRemotePath(sourceFolder);
        storage->saveConfig(config);

        std::string headId = source.getRefTable().getRef("main");
        if (headId != "")
        {
            MyArrayList<TrackedFile> files = source.getCommit(headId).getFileList();
            for (int i = 0; i < files.size(); i++)
            {
                const std::string& path = files.get(i).getPath();
                storage->writeWorkingFile(path, storage->readCommittedFile(headId, path));
            }
        }

        storage->loadRepository(*repository);   
        return "Cloned into " + targetFolder + " (you are now working in that folder)";
    }
};

#endif
