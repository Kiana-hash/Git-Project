#ifndef HISTORY_SERVICE_H
#define HISTORY_SERVICE_H

#include <string>
#include <ctime>
#include "../Core/Repository.h"
#include "../Core/Commit.h"
#include "../Core/TrackedFile.h"
#include "../DataStructures/BranchTree.h"
#include "../DataStructures/MyLinkedList.h"
#include "../DataStructures/MyArrayList.h"

class HistoryService
{
private:
    Repository* repository;

    std::string formatTime(long long milliseconds) const
    {
        std::time_t seconds = milliseconds / 1000;
        std::tm* localTime = std::localtime(&seconds);

        char buffer[20];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", localTime);
        return buffer;
    }

    void addCommitText(std::string& text, const std::string& id) const
    {
        const Commit& commit = repository->getCommit(id); 

        if (text != "")
        {
            text += "\n";
        }
        text += "commit " + commit.getHash() + "  " + commit.getAuthor();
        text += "  " + formatTime(commit.getTimestamp()) + "\n";
        text += "    " + commit.getMessage();
    }

    std::string logFromCommit(std::string id) const
    {
        std::string text = "";
        while (id != "")
        {
            addCommitText(text, id);
            id = repository->getCommit(id).getParentHash();
        }
        return text;
    }

    std::string logFromBranch(std::string branch) const
    {
        BranchTree& tree = repository->getBranchTree();
        std::string wanted = repository->getHeadCommitId();  
        std::string text = "";

        while (branch != "" && wanted != "")
        {
            const MyLinkedList<std::string>& commits = tree.getCommits(branch);

            MyLinkedList<std::string>::Node* node = commits.getTail();
            while (node != nullptr && node->value != wanted)
            {
                node = node->prev;
            }

            if (node != nullptr)
            {
                while (node != nullptr)
                {
                    addCommitText(text, node->value);
                    node = node->prev;
                }
                wanted = tree.getForkCommitId(branch);
            }

            branch = tree.getParentName(branch);   
        }
        return text;
    }

public:
    HistoryService(Repository* repositoryInMemory)
    {
        repository = repositoryInMemory;
    }

    std::string log() const
    {
        repository->requireInitialized();

        if (!repository->hasHeadCommit())
        {
            return "No commits yet";
        }
        if (repository->isHeadDetached())
        {
            return logFromCommit(repository->getHead());
        }
        return logFromBranch(repository->getCurrentBranchName());
    }

    std::string show(const std::string& id) const
    {
        repository->requireInitialized();
        const Commit& commit = repository->getCommit(id);   

        std::string text = "";
        addCommitText(text, id);

        Commit parent;
        if (!commit.isFirstCommit())
        {
            parent = repository->getCommit(commit.getParentHash());
            text += "\nParent: " + parent.getHash();
        }
        text += "\nChanges:";

        MyArrayList<TrackedFile> files = commit.getFileList();
        for (int i = 0; i < files.size(); i++)
        {
            if (files.get(i).getSourceCommitId() == id)
            {
                std::string label = "new";
                if (parent.hasFile(files.get(i).getPath()))
                {
                    label = "modified";
                }
                text += "\n    " + label + ": " + files.get(i).getPath();
            }
        }

        MyArrayList<TrackedFile> oldFiles = parent.getFileList();
        for (int i = 0; i < oldFiles.size(); i++)
        {
            if (!commit.hasFile(oldFiles.get(i).getPath()))
            {
                text += "\n    deleted: " + oldFiles.get(i).getPath();
            }
        }
        return text;
    }
};

#endif
