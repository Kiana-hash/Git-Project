#ifndef CLI_H
#define CLI_H

#include <string>
#include <exception>
#include "ConsoleView.h"
#include "../Service/RepositoryService.h"
#include "../Service/WorkspaceService.h"
#include "../Service/CommitService.h"
#include "../Service/HistoryService.h"
#include "../Service/BranchService.h"
#include "../Service/MergeService.h"
#include "../Service/RemoteService.h"
#include "../Exceptions/VcsException.h"


const int MAX_WORDS = 50;

class CLI
{
private:
    RepositoryService* repositoryService;
    WorkspaceService* workspaceService;
    CommitService* commitService;
    HistoryService* historyService;
    BranchService* branchService;
    MergeService* mergeService;
    RemoteService* remoteService;
    ConsoleView* view;

    std::string trim(const std::string& text) const
    {
        int start = 0;
        int end = (int)text.size();

        while (start < end && (text[start] == ' ' || text[start] == '\t'))
        {
            start++;
        }
        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t'))
        {
            end--;
        }
        return text.substr(start, end - start);
    }

    int splitLine(const std::string& line, std::string words[]) const
    {
        int count = 0;
        std::string current = "";
        bool inQuotes = false;
        bool inWord = false;            

        for (int i = 0; i < (int)line.size(); i++)
        {
            char c = line[i];

            if (c == '"')
            {
                inQuotes = !inQuotes;
                inWord = true;
            }
            else if ((c == ' ' || c == '\t') && !inQuotes)
            {
                if (inWord)
                {
                    if (count == MAX_WORDS)
                    {
                        throw InvalidCommandException("Too many words in the command");
                    }
                    words[count] = current;
                    count++;
                    current = "";
                    inWord = false;
                }
            }
            else
            {
                current += c;
                inWord = true;
            }
        }

        if (inQuotes)
        {
            throw InvalidCommandException("A closing quote is missing: " + line);
        }
        if (inWord)
        {
            if (count == MAX_WORDS)
            {
                throw InvalidCommandException("Too many words in the command");
            }
            words[count] = current;
            count++;
        }
        return count;
    }

    bool confirm()
    {
        view->showLine("Unsaved changes in tracked files will be lost. Continue? (y/n)");
        std::string answer;
        if (!view->readLine(answer))
        {
            return false;
        }
        answer = trim(answer);
        return answer == "y" || answer == "Y";
    }

    void requireArguments(int actual, int expected, const std::string& usage) const
    {
        if (actual != expected)
        {
            throw InvalidCommandException("Wrong arguments. Usage: " + usage);
        }
    }

    std::string helpText() const
    {
        return "Commands:\n"
               "  git init                        Create a repository in this folder\n"
               "  git register <name> <email>     Set the author (use \"\" around a name with spaces)\n"
               "  git add <path | .>              Stage a file, a folder or everything\n"
               "  git rm <file_path>              Delete a file and stage its deletion\n"
               "  git restore <file_path>         Undo the changes made to a file\n"
               "  git restore --staged <file>     Remove a file from staging\n"
               "  git ls-files                    List the tracked files\n"
               "  git blocks <path>               Show the changed blocks of a file\n"
               "  git commit -m \"<message>\"       Save the staged changes as a commit\n"
               "  git status                      Show the state of the files\n"
               "  git log                         Show the commit history\n"
               "  git show <commit_id>            Show one commit and its changes\n"
               "  git search \"<keyword>\"          Search the commit messages\n"
               "  git search --prefix \"<prefix>\"  Search branch names and commit words by prefix\n"
               "  git branch                      List the branches\n"
               "  git branch <name>               Create a new branch\n"
               "  git checkout <branch | id>      Switch to a branch or to an old commit\n"
               "  git revert <commit_id>          Undo one commit with a new commit\n"
               "  git reset [--soft | --mixed | --hard] <commit_id>\n"
               "                                  Move the branch back to an older commit\n"
               "  git reset --undo                Undo the last change of a branch pointer\n"
               "  git merge <source_branch>       Merge a branch into the current branch\n"
               "  git merge --abort               Cancel a merge that has conflicts\n"
               "  git conflict resolve <file> --use <ours | theirs | manual>\n"
               "                                  Solve the conflict of one file\n"
               "  git remote <remote_path>        Set the remote folder\n"
               "  git clone <remote> <local>      Copy a repository and move into it\n"
               "  git push <branch_name>          Send a branch to the remote\n"
               "  git pull <branch_name>          Get a branch's new commits from the remote\n"
               "  git pull-request <source> <target> -m \"<title>\"\n"
               "                                  Ask to merge source into target on the remote\n"
               "  git pull-request --list         Show all pull requests\n"
               "  git pull-request --accept <id>  Merge an open pull request\n"
               "  git pull-request --reject <id>  Reject an open pull request\n"
               "  help                            Show this list\n"
               "  exit                            Leave the program";
    }

public:
    CLI(RepositoryService* repository, WorkspaceService* workspace, CommitService* commits, HistoryService* history,
        BranchService* branches, MergeService* merges,
        RemoteService* remotes, ConsoleView* consoleView)
    {
        repositoryService = repository;
        workspaceService = workspace;
        commitService = commits;
        historyService = history;
        branchService = branches;
        mergeService = merges;
        remoteService = remotes;
        view = consoleView;
    }

    std::string execute(const std::string& line)
    {
        std::string words[MAX_WORDS];
        int count = splitLine(line, words);

        if (count == 0)
        {
            return "";
        }
        if (words[0] != "git")
        {
            throw InvalidCommandException("Unknown command: " + words[0] + " (type help to see the commands)");
        }
        if (count == 1)
        {
            throw InvalidCommandException("Missing command after git (type help to see the commands)");
        }

        std::string command = words[1];
        int argumentCount = count - 2;

        if (command == "init")
        {
            requireArguments(argumentCount, 0, "git init");
            return repositoryService->init();
        }
        if (command == "register")
        {
            requireArguments(argumentCount, 2, "git register <name> <email>");
            return repositoryService->registerUser(words[2], words[3]);
        }
        if (command == "add")
        {
            requireArguments(argumentCount, 1, "git add <path | .>");
            return workspaceService->add(words[2]);
        }
        if (command == "rm")
        {
            requireArguments(argumentCount, 1, "git rm <file_path>");
            return workspaceService->removeFile(words[2]);
        }
        if (command == "restore")
        {
            if (argumentCount >= 1 && words[2] == "--staged")
            {
                requireArguments(argumentCount, 2, "git restore --staged <file_path>");
                return workspaceService->unstage(words[3]);
            }
            requireArguments(argumentCount, 1, "git restore [--staged] <file_path>");
            return workspaceService->restore(words[2]);
        }
        if (command == "ls-files")
        {
            requireArguments(argumentCount, 0, "git ls-files");
            return workspaceService->listFiles();
        }
        if (command == "blocks")
        {
            requireArguments(argumentCount, 1, "git blocks <path>");
            return workspaceService->blocks(words[2]);
        }
        if (command == "commit")
        {
            requireArguments(argumentCount, 2, "git commit -m \"<message>\"");
            if (words[2] != "-m")
            {
                throw InvalidCommandException("Wrong arguments. Usage: git commit -m \"<message>\"");
            }
            return commitService->commit(words[3]);
        }
        if (command == "status")
        {
            requireArguments(argumentCount, 0, "git status");
            return workspaceService->status();
        }

        if (command == "log")
        {
            requireArguments(argumentCount, 0, "git log");
            return historyService->log();
        }

        if (command == "show")
        {
            requireArguments(argumentCount, 1, "git show <commit_id>");
            return historyService->show(words[2]);
        }

        if (command == "search")
        {
            if (argumentCount > 0 && words[2] == "--prefix")
            {
                requireArguments(
                    argumentCount,
                    2,
                    "git search --prefix \"<prefix>\""
                );
                return historyService->searchPrefix(words[3]);
            }

            requireArguments(argumentCount, 1, "git search \"<keyword>\"");
            return historyService->search(words[2]);
        }

        if (command == "branch")
        {
            if (argumentCount == 0)
            {
                return branchService->listBranches();
            }
            requireArguments(argumentCount, 1, "git branch [<branch_name>]");
            return branchService->createBranch(words[2]);
        }

        if (command == "checkout")
        {
            requireArguments(argumentCount, 1, "git checkout <branch_name | commit_id>");
            return branchService->checkout(words[2]);
        }

        if (command == "revert")
        {
            requireArguments(argumentCount, 1, "git revert <commit_id>");
            return mergeService->revert(words[2]);
        }

        if (command == "reset")
        {
            std::string usage = "git reset [--soft | --mixed | --hard] <commit_id>  or  git reset --undo";

            if (argumentCount == 1 && words[2] == "--undo")
            {
                branchService->checkUndo();          
                if (!confirm())
                {
                    return "Undo cancelled";
                }
                return branchService->undo();
            }

            std::string mode = "--mixed";         
            std::string id = words[2];
            if (argumentCount == 2)
            {
                mode = words[2];
                id = words[3];
            }
            else
            {
                requireArguments(argumentCount, 1, usage);
            }

            if ((mode != "--soft" && mode != "--mixed" && mode != "--hard") || id.substr(0, 2) == "--")
            {
                throw InvalidCommandException("Wrong arguments. Usage: " + usage);
            }

            if (mode == "--hard")
            {
                branchService->checkReset(id);
                if (!confirm())
                {
                    return "Reset cancelled";
                }
            }
            return branchService->reset(mode, id);
        }
        if (command == "merge")
        {
            requireArguments(argumentCount, 1, "git merge <source_branch | --abort>");
            if (words[2] == "--abort")
            {
                return mergeService->abortMerge();
            }
            return mergeService->merge(words[2]);
        }

        if (command == "conflict")
        {
            std::string usage = "git conflict resolve <file_path> --use <ours | theirs | manual>";
            requireArguments(argumentCount, 4, usage);
            if (words[2] != "resolve" || words[4] != "--use")
            {
                throw InvalidCommandException("Wrong arguments. Usage: " + usage);
            }
            return mergeService->resolveConflict(words[3], words[5]);
        }

        if (command == "remote")
        {
            requireArguments(argumentCount, 1, "git remote <remote_path>");
            return remoteService->setRemote(words[2]);
        }

        if (command == "clone")
        {
            requireArguments(argumentCount, 2, "git clone <remote_path> <local_path>");
            return remoteService->clone(words[2], words[3]);
        }

        if (command == "push")
        {
            requireArguments(argumentCount, 1, "git push <branch_name>");
            return remoteService->push(words[2]);
        }

        if (command == "pull")
        {
            requireArguments(argumentCount, 1, "git pull <branch_name>");
            return remoteService->pull(words[2]);
        }

        if (command == "pull-request")
        {
            if (words[2] == "--list")
            {
                requireArguments(argumentCount, 1, "git pull-request --list");
                return remoteService->listPullRequests();
            }
            if (words[2] == "--accept")
            {
                requireArguments(argumentCount, 2, "git pull-request --accept <id>");
                return remoteService->acceptPullRequest(words[3]);
            }
            if (words[2] == "--reject")
            {
                requireArguments(argumentCount, 2, "git pull-request --reject <id>");
                return remoteService->rejectPullRequest(words[3]);
            }

            std::string usage = "git pull-request <source_branch> <target_branch> -m \"<title>\"";
            requireArguments(argumentCount, 4, usage);
            if (words[4] != "-m")
            {
                throw InvalidCommandException("Wrong arguments. Usage: " + usage);
            }
            return remoteService->createPullRequest(words[2], words[3], words[5]);
        }

        throw InvalidCommandException("Unknown git command: " + command + " (type help to see the commands)");
    }

    void run()
    {
        while (true)
        {
            view->showPrompt();

            std::string line;
            if (!view->readLine(line))
            {
                break;                            
            }

            line = trim(line);
            if (line.empty())
            {
                continue;
            }
            if (line == "exit")
            {
                break;
            }
            if (line == "help")
            {
                view->showLine(helpText());
                continue;
            }

            try
            {
                std::string result = execute(line);
                if (!result.empty())
                {
                    view->showLine(result);
                }
            }
            catch (const VcsException& error)   
            {
                view->showError(error.what());
            }
            catch (const std::exception& error)   
            {
                view->showError(std::string("Unexpected problem: ") + error.what());
            }
        }
    }
};

#endif
