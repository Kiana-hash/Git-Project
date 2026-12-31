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
#include "../DataStructures/MyPriorityQueue.h"
#include "../DataStructures/MyTrie.h"

class HistoryService
{
private:
    Repository* repository;

    struct SearchResult
    {
        int score;
        long long time;
        std::string id;

        bool operator<(const SearchResult& other) const
        {
            if (score != other.score)
            {
                return score < other.score;
            }
            return time < other.time;
        }
    };

    struct PrefixSearchResult
    {
        long long time;
        std::string id;

        bool operator<(const PrefixSearchResult& other) const
        {
            if (time != other.time)
            {
                return time < other.time;
            }
            return id < other.id;
        }
    };

    int countMatches(const std::string& message, const std::string& keyword) const
    {
        int count = 0;
        std::size_t position = message.find(keyword);

        while (position != std::string::npos)
        {
            count++;
            position = message.find(keyword, position + keyword.size()); 
        }
        return count;
    }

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

    std::string search(const std::string& keyword) const
    {
        repository->requireInitialized();
        if (keyword == "")
        {
            throw ValidationException("The search keyword cannot be empty");
        }

        MyPriorityQueue<SearchResult> queue;
        MyArrayList<Commit> commits = repository->getAllCommits();  

        for (int i = 0; i < commits.size(); i++)
        {
            int score = countMatches(commits.get(i).getMessage(), keyword);
            if (score > 0)
            {
                SearchResult result;
                result.score = score;
                result.time = commits.get(i).getTimestamp();
                result.id = commits.get(i).getHash();
                queue.add(result);
            }
        }

        if (queue.isEmpty())
        {
            return "No commits match: " + keyword;
        }

        std::string text = "";
        while (!queue.isEmpty())
        {
            SearchResult best = queue.extractRoot();
            addCommitText(text, best.id);
            text += "\n    matches: " + std::to_string(best.score);
        }
        return text;
    }

    std::string searchPrefix(const std::string& prefix) const
    {
        repository->requireInitialized();

        if (prefix.empty())
        {
            throw ValidationException("The search prefix cannot be empty");
        }

        for (int i = 0; i < (int)prefix.size(); i++)
        {
            char c = prefix[i];
            bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            bool digit = c >= '0' && c <= '9';

            if (!letter && !digit && c != '-' && c != '_')
            {
                throw ValidationException(
                    "The prefix can contain English letters, digits, - and _"
                );
            }
        }

        const MyTrie& trie = repository->getTrie();
        MyArrayList<std::string> branches = trie.findBranchNames(prefix);
        MyArrayList<std::string> commitIds = trie.findCommitIds(prefix);

        MyPriorityQueue<PrefixSearchResult> queue;
        for (int i = 0; i < commitIds.size(); i++)
        {
            const std::string& id = commitIds.get(i);
            if (repository->hasCommit(id))
            {
                PrefixSearchResult result;
                result.time = repository->getCommit(id).getTimestamp();
                result.id = id;
                queue.add(result);
            }
        }

        std::string text = "Branches:";
        if (branches.isEmpty())
        {
            text += "\n  No matching branches";
        }
        else
        {
            for (int i = 0; i < branches.size(); i++)
            {
                text += "\n  " + branches.get(i);
            }
        }

        text += "\nCommits:";
        if (queue.isEmpty())
        {
            text += "\n  No matching commits";
        }
        else
        {
            while (!queue.isEmpty())
            {
                PrefixSearchResult result = queue.extractRoot();
                std::string commitText = "";
                addCommitText(commitText, result.id);
                text += "\n  " + commitText;
            }
        }

        return text;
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
