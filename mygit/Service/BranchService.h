#ifndef BRANCH_SERVICE_H
#define BRANCH_SERVICE_H

#include <string>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Repository.h"
#include "../Core/Branch.h"
#include "../Core/MergeState.h"
#include "../DataStructures/BranchTree.h"
#include "../DataStructures/MyArrayList.h"
#include "../DataStructures/MyStack.h"
#include "../Exceptions/VcsException.h"
#include "WorkspaceService.h"

class BranchService
{
private:
    IRepositoryStorage* storage;
    Repository* repository;
    WorkspaceService* workspace;

    bool isValidName(const std::string& name) const
    {
        if (name == "")
        {
            return false;
        }
        for (int i = 0; i < (int)name.size(); i++)
        {
            char c = name[i];
            bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            bool digit = c >= '0' && c <= '9';

            if (!letter && !digit && c != '-' && c != '_')
            {
                return false;
            }
        }
        return true;
    }

    std::string toLower(std::string text) const
    {
        for (int i = 0; i < (int)text.size(); i++)
        {
            if (text[i] >= 'A' && text[i] <= 'Z')
            {
                text[i] = text[i] - 'A' + 'a';
            }
        }
        return text;
    }

    bool branchExists(const std::string& name) const
    {
        MyArrayList<std::string> names = repository->getBranchTree().getBranchNames();
        for (int i = 0; i < names.size(); i++)
        {
            if (toLower(names.get(i)) == toLower(name))
            {
                return true;
            }
        }
        return false;
    }

    std::string shortId(const std::string& id) const
    {
        if (id.empty())
        {
            return "none";
        }
        return id.substr(0, 7);
    }

    void appendBranchTree(const BranchTree& tree, const std::string& branch,const std::string& prefix,
        bool lastChild,
        bool rootBranch,
        const std::string& current,
        std::string& output) const
    {
        if (!output.empty())
        {
            output += "\n";
        }

        output += prefix;
        if (!rootBranch)
        {
            if (lastChild)
            {
                output += "`-- ";
            }
            else
            {
                output += "|-- ";
            }
        }

        if (branch == current)
        {
            output += "* ";
        }
        else
        {
            output += "  ";
        }
        output += branch;

        if (!rootBranch)
        {
            output += " (fork: " + shortId(tree.getForkCommitId(branch)) + ")";
        }

        const RefTable& refs = repository->getRefTable();
        if (refs.hasRef(branch))
        {
            output += " [tip: " + shortId(refs.getRef(branch)) + "]";
        }

        MyArrayList<std::string> children = tree.getChildNames(branch);
        std::string childPrefix = prefix;
        if (!rootBranch)
        {
            if (lastChild)
            {
                childPrefix += "    ";
            }
            else
            {
                childPrefix += "|   ";
            }
        }

        for (int i = 0; i < children.size(); i++)
        {
            appendBranchTree(tree, children.get(i), childPrefix,
                             i == children.size() - 1, false,
                             current, output);
        }
    }

    void requireResetAllowed() const
    {
        repository->requireInitialized();

        if (!repository->hasHeadCommit())
        {
            throw ValidationException("Cannot reset before the first commit");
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
    }

    void checkChildBranches(const std::string& branch, const std::string& targetId) const
    {
        const BranchTree& tree = repository->getBranchTree();
        MyArrayList<std::string> children = tree.getChildNames(branch);

        for (int i = 0; i < children.size(); i++)
        {
            if (!repository->isInHistory(targetId, tree.getForkCommitId(children.get(i))))
            {
                throw ValidationException("Cannot move " + branch + " there: the branch "
                                          + children.get(i) + " starts from a later commit");
            }
        }
    }

    void moveBranch(const std::string& branch, const std::string& targetId)
    {
        Branch info = storage->loadBranch(branch);

        std::string forkId = "";
        if (info.getParentName() != "")
        {
            std::string parentHead = storage->loadRef(info.getParentName());
            forkId = targetId;
            while (!repository->isInHistory(parentHead, forkId))
            {
                forkId = repository->getCommit(forkId).getParentHash();
            }
        }

        storage->saveBranch(Branch(branch, info.getParentName(), forkId, targetId));
        storage->loadRepository(*repository);
    }

public:
    BranchService(IRepositoryStorage* repositoryStorage, Repository* repositoryInMemory,
                  WorkspaceService* workspaceService)
    {
        storage = repositoryStorage;
        repository = repositoryInMemory;
        workspace = workspaceService;
    }

    std::string createBranch(const std::string& name)
    {
        repository->requireInitialized();

        if (!isValidName(name))
        {
            throw ValidationException("Invalid branch name: use English letters, digits, - and _");
        }
        if (!repository->hasHeadCommit())
        {
            throw ValidationException("Cannot create a branch before the first commit");
        }
        if (repository->isHeadDetached())
        {
            throw DetachedHeadException("HEAD is detached: checkout a branch first");
        }
        if (branchExists(name))
        {
            throw ValidationException("The branch already exists: " + name);
        }

        std::string parent = repository->getCurrentBranchName();
        std::string commitId = repository->getHeadCommitId();

        storage->saveBranch(Branch(name, parent, commitId, commitId));

        repository->addBranch(name, parent, commitId);
        repository->getRefTable().setRef(name, commitId);

        return "Created branch '" + name + "'";
    }

    std::string checkout(const std::string& target)
    {
        repository->requireInitialized();

        if (!repository->hasHeadCommit())
        {
            throw ValidationException("Cannot checkout before the first commit");
        }
        std::string mergeState = storage->loadMergeState();
        if (mergeState != "")
        {
            throw MergeInProgressException(MergeState::inProgressMessage(mergeState));
        }

        std::string commitId;
        std::string newHead;         

        if (repository->getRefTable().hasRef(target))         
        {
            commitId = repository->getRefTable().getRef(target);
            newHead = "ref: " + target;
        }
        else if (repository->hasCommit(target))         
        {
            commitId = target;
            newHead = target;
        }
        else
        {
            throw NotFoundException("No branch or commit is called: " + target);
        }

        if (!workspace->isClean())
        {
            throw ValidationException("You have uncommitted changes or untracked files (see git status)");
        }

        workspace->switchFiles(repository->getHeadCommitId(), commitId);

        storage->writeHead(newHead);
        repository->setHead(newHead);

        if (repository->isHeadDetached())
        {
            return "HEAD is now detached at " + commitId;
        }
        return "Switched to branch '" + target + "'";
    }

    void checkReset(const std::string& targetId) const
    {
        requireResetAllowed();

        if (!repository->hasCommit(targetId))
        {
            throw NotFoundException("Commit not found: " + targetId);
        }
        if (!repository->isInHistory(repository->getHeadCommitId(), targetId))
        {
            throw ValidationException("That commit is not in the history of this branch");
        }
        checkChildBranches(repository->getCurrentBranchName(), targetId);
    }

    std::string reset(const std::string& mode, const std::string& targetId)
    {
        checkReset(targetId);

        std::string branch = repository->getCurrentBranchName();
        std::string oldId = repository->getHeadCommitId();

        if (mode == "--soft")
        {
            workspace->stageDifference(oldId, targetId);
        }
        else if (mode == "--hard")
        {
            workspace->resetFiles(oldId, targetId);
        }
        else
        {
            storage->clearStaging();
        }

        moveBranch(branch, targetId);
        if (oldId != targetId)
        {
            storage->pushUndo(branch, oldId);
        }

        return "Moved " + branch + " to " + targetId.substr(0, 7);
    }

    std::string checkUndo() const
    {
        repository->requireInitialized();

        MyStack<std::string> stack = storage->loadUndoStack();
        if (stack.isEmpty())
        {
            throw ValidationException("There is nothing to undo");
        }
        requireResetAllowed();

        std::string line = stack.top();               
        int space = (int)line.find(' ');
        std::string branch = line.substr(0, space);
        std::string targetId = line.substr(space + 1);

        if (branch != repository->getCurrentBranchName())
        {
            throw ValidationException("The last operation changed the branch " + branch
                                      + ". Checkout that branch first");
        }
        if (!repository->hasCommit(targetId))
        {
            throw NotFoundException("Commit not found: " + targetId);
        }
        checkChildBranches(branch, targetId);
        return targetId;
    }

    std::string undo()
    {
        std::string targetId = checkUndo();
        std::string branch = repository->getCurrentBranchName();

        workspace->resetFiles(repository->getHeadCommitId(), targetId);
        moveBranch(branch, targetId);

        MyStack<std::string> stack = storage->loadUndoStack();
        stack.pop();                                    
        storage->saveUndoStack(stack);

        return "Undone: " + branch + " is back at " + targetId.substr(0, 7);
    }

    std::string listBranches() const
    {
        repository->requireInitialized();
        if (!repository->hasHeadCommit())
        {
            throw ValidationException("Cannot list branches before the first commit");
        }

        std::string current = "";    
        if (!repository->isHeadDetached())
        {
            current = repository->getCurrentBranchName();
        }

        const BranchTree& tree = repository->getBranchTree();
        MyArrayList<std::string> names = tree.getBranchNames();

        if (names.isEmpty())
        {
            return "No branches";
        }

        std::string output = "";

    
        for (int i = 0; i < names.size(); i++)
        {
            if (tree.getParentName(names.get(i)).empty())
            {
                appendBranchTree(
                    tree,
                    names.get(i),
                    "",
                    true,
                    true,
                    current,
                    output
                );
            }
        }

        return output;
    }
};

#endif
