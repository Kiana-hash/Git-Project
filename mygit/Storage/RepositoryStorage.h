#ifndef REPOSITORY_STORAGE_H
#define REPOSITORY_STORAGE_H

#include <string>
#include <filesystem>
#include "IRepositoryStorage.h"
#include "FileManager.h"
#include "../Core/Config.h"
#include "../Core/PullRequest.h"
#include "../Core/Commit.h"
#include "../Core/RefTable.h"
#include "../DataStructures/BranchTree.h"
#include "../DataStructures/MyStack.h"
#include "../Core/StagingArea.h"
#include "../Core/ChangeType.h"
#include "../Exceptions/VcsException.h"

class RepositoryStorage : public IRepositoryStorage
{
private:
    std::string rootPath;  
    std::string repoPath;  
    FileManager files;

    std::string toLower(const std::string& text) const
    {
        std::string result = text;
        for (int i = 0; i < (int)result.size(); i++)
        {
            if (result[i] >= 'A' && result[i] <= 'Z')
            {
                result[i] = (char)(result[i] + 32);
            }
        }
        return result;
    }

    void checkPath(const std::string& path) const
    {
        std::filesystem::path p(path);
        if (path.empty() || p.is_absolute() || p.has_root_name())
        {
            throw InvalidPathException("Invalid path: " + path);
        }
        for (const std::filesystem::path& part : p)
        {
            std::string name = part.string();
            if (name == ".." || toLower(name) == ".mygit")
            {
                throw InvalidPathException("Invalid path: " + path);
            }
        }
    }

    std::string cleanRelative(const std::string& path) const
    {
        checkPath(path);

        std::string clean = std::filesystem::path(path).lexically_normal().generic_string();
        int length = (int)clean.size();
        while (length > 0 && clean[length - 1] == '/')
        {
            length--;
        }
        clean = clean.substr(0, length);

        if (clean.empty() || clean == ".")
        {
            throw InvalidPathException("Invalid path: " + path);
        }
        return clean;
    }

    void checkId(const std::string& id) const
    {
        if (id.empty() || id == "." || id == ".." ||
            id.find('/') != std::string::npos || id.find('\\') != std::string::npos ||
            id.find(':') != std::string::npos)
        {
            throw InvalidPathException("Invalid ID: " + id);
        }
    }

    void checkReady() const
    {
        if (!isInitialized())
        {
            throw NotInitializedException("This folder is not a repository. Run \"git init\" first");
        }
    }

    std::string commitIdOfInfoPath(const std::string& path) const
    {
        std::string ending = "/info";
        int length = (int)path.size();
        if (length <= (int)ending.size() || path.substr(length - (int)ending.size()) != ending)
        {
            return "";
        }

        std::string id = path.substr(0, length - (int)ending.size());
        if (id.find('/') != std::string::npos)
        {
            return "";
        }
        return id;
    }

    std::string commitFolder(const std::string& id) const
    {
        checkId(id);
        return repoPath + "/commits/" + id;
    }

    long long toNumber(const std::string& text) const
    {
        try
        {
            return std::stoll(text);
        }
        catch (const std::exception&)
        {
            throw StorageException("RepositoryStorage: not a number: " + text);
        }
    }

    void addBranchCommits(BranchTree& tree, const Branch& branch) const
    {
        MyArrayList<std::string> ids;
        std::string id = branch.getLatestCommitId();
        while (id != "" && id != branch.getForkCommitId())
        {
            ids.add(id);
            id = loadCommit(id).getParentHash();
        }

        for (int i = ids.size() - 1; i >= 0; i--)
        {
            tree.addCommit(branch.getName(), ids.get(i));
        }
    }

public:
    RepositoryStorage(const std::string& root)
    {
        setRoot(root);
    }

    void setRoot(const std::string& folder) override
    {
        try
        {
            rootPath = std::filesystem::absolute(folder).lexically_normal().generic_string();
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw StorageException("RepositoryStorage: invalid project folder: " + folder);
        }

        int length = (int)rootPath.size();
        while (length > 1 && rootPath[length - 1] == '/')
        {
            length--;
        }
        rootPath = rootPath.substr(0, length);

        repoPath = rootPath + "/.mygit";
    }

    std::string getRoot() const override
    {
        return rootPath;
    }

    std::string resolvePath(const std::string& path) const override
    {
        std::filesystem::path full = std::filesystem::path(rootPath) / path;
        std::string result = full.lexically_normal().generic_string();

        int length = (int)result.size();
        while (length > 1 && result[length - 1] == '/')
        {
            length--;
        }
        return result.substr(0, length);
    }

    bool isFreeFolder() const override
    {
        return files.isMissingOrEmpty(rootPath);
    }

    void copyCommit(const std::string& id, const std::string& otherRoot) override
    {
        checkReady();
        std::string source = commitFolder(id);
        std::string destination = otherRoot + "/.mygit/commits/" + id;

        MyArrayList<std::string> paths = files.listFiles(source);
        for (int i = 0; i < paths.size(); i++)
        {
            if (paths.get(i) != "info")
            {
                files.copyFile(source + "/" + paths.get(i), destination + "/" + paths.get(i));
            }
        }
        files.copyFile(source + "/info", destination + "/info");
    }

    bool isInitialized() const override
    {
        return files.directoryExists(repoPath);
    }

    std::string getPath() const override
    {
        return repoPath;
    }

    void loadRepository(Repository& repository) const override
    {
        checkReady();
        repository.clear();

        MyArrayList<std::string> paths = files.listFiles(repoPath + "/commits");
        for (int i = 0; i < paths.size(); i++)
        {
            std::string id = commitIdOfInfoPath(paths.get(i));
            if (id != "")
            {
                repository.addCommit(loadCommit(id));
            }
        }

        repository.getBranchTree() = loadBranchTree();
        repository.getRefTable() = loadRefs();
        repository.rebuildTrie();

        std::string head = readHead();
        int length = (int)head.size();
        while (length > 0 && (head[length - 1] == '\n' || head[length - 1] == ' '))
        {
            length--;
        }
        repository.setHead(head.substr(0, length));
        repository.setInitialized(true);     
    }

    void initialize() override
    {
        if (isInitialized())
        {
            throw AlreadyInitializedException("A repository already exists in " + repoPath);
        }
        files.createDirectory(repoPath + "/staging/files");
        files.createDirectory(repoPath + "/refs/heads");
        files.createDirectory(repoPath + "/commits");
        files.writeFile(repoPath + "/HEAD", "ref: main");
        saveBranch(Branch("main", "", "", ""));
        saveConfig(Config());
        files.writeFile(repoPath + "/staging/index", "0\n");
    }

    std::string readHead() const override
    {
        checkReady();
        return files.readFile(repoPath + "/HEAD");
    }

    void writeHead(const std::string& head) override
    {
        checkReady();
        if (head.substr(0, 5) == "ref: ")
        {
            checkPath(head.substr(5));
        }
        else
        {
            checkId(head);
        }
        files.writeFile(repoPath + "/HEAD", head);
    }

    void saveConfig(const Config& config) override
    {
        std::string text = "";
        text += config.getUserName() + "\n";
        text += config.getUserEmail() + "\n";
        text += config.getRemotePath() + "\n";
        files.writeFile(repoPath + "/config", text);
    }

    Config loadConfig() const override
    {
        checkReady();
        MyArrayList<std::string> lines = files.readLines(repoPath + "/config");
        Config config;
        config.setUser(lines.get(0), lines.get(1));
        config.setRemotePath(lines.get(2));
        return config;
    }

    void saveBranch(const Branch& branch) override
    {
        checkReady();
        checkPath(branch.getName());

        std::string text = "";
        text += branch.getLatestCommitId() + "\n";
        text += branch.getParentName() + "\n";
        text += branch.getForkCommitId() + "\n";
        files.writeFile(repoPath + "/refs/heads/" + branch.getName(), text);
    }

    Branch loadBranch(const std::string& name) const override
    {
        checkReady();
        checkPath(name);
        if (!files.fileExists(repoPath + "/refs/heads/" + name))
        {
            throw NotFoundException("Branch not found: " + name);
        }

        MyArrayList<std::string> lines = files.readLines(repoPath + "/refs/heads/" + name);
        return Branch(name, lines.get(1), lines.get(2), lines.get(0));
    }

    void saveRef(const std::string& branch, const std::string& commitId) override
    {
        if (!commitId.empty())
        {
            checkId(commitId);
        }
        Branch info = loadBranch(branch);
        info.setLatestCommitId(commitId);
        saveBranch(info);
    }

    std::string loadRef(const std::string& branch) const override
    {
        return loadBranch(branch).getLatestCommitId();
    }

    RefTable loadRefs() const override
    {
        checkReady();
        RefTable refs;
        MyArrayList<std::string> names = files.listFiles(repoPath + "/refs/heads");
        for (int i = 0; i < names.size(); i++)
        {
            refs.setRef(names.get(i), loadRef(names.get(i)));
        }
        return refs;
    }

    BranchTree loadBranchTree() const override
    {
        checkReady();
        MyArrayList<std::string> names = files.listFiles(repoPath + "/refs/heads");
        BranchTree tree;


        while (tree.size() < names.size())
        {
            int sizeBefore = tree.size();

            for (int i = 0; i < names.size(); i++)
            {
                Branch branch = loadBranch(names.get(i));
                std::string parent = branch.getParentName();

                bool notAdded = !tree.containsBranch(branch.getName());
                bool parentReady = parent == "" || tree.containsBranch(parent);

                if (notAdded && parentReady)
                {
                    tree.addBranch(branch.getName(), parent, branch.getForkCommitId());
                    addBranchCommits(tree, branch);
                }
            }

            if (tree.size() == sizeBefore)
            {
                throw StorageException("RepositoryStorage: a parent branch is missing");
            }
        }
        return tree;
    }

    void savePullRequest(const PullRequest& request) override
    {
        checkReady();
        std::string text = "";
        text += request.getTitle() + "\n";
        text += request.getSourceBranch() + "\n";
        text += request.getTargetBranch() + "\n";
        text += request.getStatus() + "\n";
        files.writeFile(repoPath + "/pull-requests/" + std::to_string(request.getId()), text);
    }

    MyArrayList<PullRequest> loadPullRequests() const override
    {
        checkReady();
        MyArrayList<PullRequest> requests;

        int id = 1;
        std::string path = repoPath + "/pull-requests/1";
        while (files.fileExists(path))
        {
            MyArrayList<std::string> lines = files.readLines(path);
            requests.add(PullRequest(id, lines.get(0), lines.get(1), lines.get(2), lines.get(3)));
            id++;
            path = repoPath + "/pull-requests/" + std::to_string(id);
        }
        return requests;
    }

    void saveMergeState(const std::string& content) override
    {
        checkReady();
        files.writeFile(repoPath + "/MERGE_STATE", content);
    }

    std::string loadMergeState() const override
    {
        checkReady();
        if (!files.fileExists(repoPath + "/MERGE_STATE"))
        {
            return "";
        }
        return files.readFile(repoPath + "/MERGE_STATE");
    }

    void clearMergeState() override
    {
        checkReady();
        if (files.fileExists(repoPath + "/MERGE_STATE"))
        {
            files.deleteFile(repoPath + "/MERGE_STATE");
        }
    }

    void pushUndo(const std::string& branch, const std::string& commitId) override
    {
        MyStack<std::string> stack = loadUndoStack();
        stack.push(branch + " " + commitId);
        saveUndoStack(stack);
    }

    MyStack<std::string> loadUndoStack() const override
    {
        checkReady();
        MyStack<std::string> stack;
        if (!files.fileExists(repoPath + "/UNDO_STACK"))
        {
            return stack;
        }

        MyArrayList<std::string> lines = files.readLines(repoPath + "/UNDO_STACK");
        for (int i = 0; i < lines.size(); i++)
        {
            if (lines.get(i) != "")
            {
                stack.push(lines.get(i));
            }
        }
        return stack;
    }

    void saveUndoStack(const MyStack<std::string>& stack) override
    {
        checkReady();
        MyStack<std::string> copy = stack;
        std::string text = "";
        while (!copy.isEmpty())
        {
            text = copy.pop() + "\n" + text;    
        }
        files.writeFile(repoPath + "/UNDO_STACK", text);
    }

    void saveStagingArea(const StagingArea& staging) override
    {
        checkReady();
        MyArrayList<StagedEntry> entries = staging.getEntries();
        std::string text = std::to_string(entries.size()) + "\n";

        for (int i = 0; i < entries.size(); i++)
        {
            const StagedEntry& e = entries.get(i);
            checkPath(e.getPath());
            text += e.getPath() + "\n";
            text += changeTypeToString(e.getType()) + "\n";
            text += e.getHash() + "\n";
        }
        files.writeFile(repoPath + "/staging/index", text);
    }

    StagingArea loadStagingArea() const override
    {
        checkReady();
        MyArrayList<std::string> lines = files.readLines(repoPath + "/staging/index");
        int next = 0;

        StagingArea staging;
        int count = toNumber(lines.get(next++));

        for (int i = 0; i < count; i++)
        {
            std::string path = lines.get(next++);
            std::string type = lines.get(next++);
            std::string hash = lines.get(next++);

            checkPath(path);
            staging.stage(StagedEntry(path, changeTypeFromString(type), hash));
        }
        return staging;
    }

    void saveStagedFile(const std::string& path, const std::string& content) override
    {
        checkReady();
        checkPath(path);
        files.writeFile(repoPath + "/staging/files/" + path, content);
    }

    std::string readStagedFile(const std::string& path) const override
    {
        checkReady();
        checkPath(path);
        return files.readFile(repoPath + "/staging/files/" + path);
    }

    void deleteStagedFile(const std::string& path) override
    {
        checkReady();
        checkPath(path);
        std::string folder = repoPath + "/staging/files";

        if (files.fileExists(folder + "/" + path))
        {
            files.deleteFile(folder + "/" + path);
            files.deleteEmptyParentFolders(folder, path);
        }
    }

    void clearStaging() override
    {
        checkReady();
        files.deleteDirectory(repoPath + "/staging");
        files.createDirectory(repoPath + "/staging/files");
        files.writeFile(repoPath + "/staging/index", "0\n");
    }

    void saveCommit(const Commit& commit) override
    {
        checkReady();
        std::string folder = commitFolder(commit.getHash());

        if (files.fileExists(folder + "/info"))
        {
            throw StorageException("RepositoryStorage: commit already exists");
        }
        MyArrayList<TrackedFile> tracked = commit.getFileList();

        for (int i = 0; i < tracked.size(); i++)
        {
            const TrackedFile& f = tracked.get(i);
            checkPath(f.getPath());
            checkId(f.getSourceCommitId());
            if (f.getSourceCommitId() == commit.getHash())
            {
                if (!files.fileExists(repoPath + "/staging/files/" + f.getPath()))
                {
                    throw StorageException("RepositoryStorage: staged copy missing: " + f.getPath());
                }
            }
            else if (!files.fileExists(commitFolder(f.getSourceCommitId()) + "/files/" + f.getPath()))
            {
                throw StorageException("RepositoryStorage: source file missing: " + f.getPath());
            }
        }

        std::string text = "";
        text += commit.getHash() + "\n";
        text += commit.getParentHash() + "\n";
        text += commit.getAuthor() + "\n";
        text += std::to_string(commit.getTimestamp()) + "\n";
        text += commit.getMessage() + "\n";
        text += std::to_string(tracked.size()) + "\n";

        for (int i = 0; i < tracked.size(); i++)
        {
            const TrackedFile& f = tracked.get(i);
            text += f.getPath() + "\n";
            text += f.getHash() + "\n";
            text += f.getSourceCommitId() + "\n";
        }

        files.createDirectory(folder + "/files");
        for (int i = 0; i < tracked.size(); i++)
        {
            const TrackedFile& f = tracked.get(i);
            if (f.getSourceCommitId() == commit.getHash())
            {
                files.copyFile(repoPath + "/staging/files/" + f.getPath(),
                               folder + "/files/" + f.getPath());
            }
        }
        files.writeFile(folder + "/info", text);
    }

    Commit loadCommit(const std::string& id) const override
    {
        checkReady();
        std::string folder = commitFolder(id);
        if (!files.fileExists(folder + "/info"))
        {
            throw NotFoundException("Commit not found: " + id);
        }

        MyArrayList<std::string> lines = files.readLines(folder + "/info");
        int next = 0;

        std::string hash = lines.get(next++);
        std::string parent = lines.get(next++);
        std::string author = lines.get(next++);
        long long time = toNumber(lines.get(next++));
        std::string message = lines.get(next++);
        int count = toNumber(lines.get(next++));

        if (hash != id)
        {
            throw StorageException("RepositoryStorage: invalid commit info: " + id);
        }

        Commit commit(hash, parent, author, time, message);

        for (int i = 0; i < count; i++)
        {
            std::string path = lines.get(next++);
            std::string fileHash = lines.get(next++);
            std::string source = lines.get(next++);

            checkPath(path);
            checkId(source);
            commit.addFile(TrackedFile(path, fileHash, source));
        }
        return commit;
    }

    std::string readCommittedFile(const std::string& commitId, const std::string& path) const override
    {
        checkReady();
        checkPath(path);
        Commit commit = loadCommit(commitId);
        const TrackedFile& tracked = commit.getFile(path);
        return files.readFile(commitFolder(tracked.getSourceCommitId()) + "/files/" + path);
    }

    std::string normalizePath(const std::string& path) const override
    {
        return cleanRelative(path);
    }

    bool workingFileExists(const std::string& path) const override
    {
        return files.fileExists(rootPath + "/" + cleanRelative(path));
    }

    std::string readWorkingFile(const std::string& path) const override
    {
        return files.readFile(rootPath + "/" + cleanRelative(path));
    }

    void writeWorkingFile(const std::string& path, const std::string& content) override
    {
        files.writeFile(rootPath + "/" + cleanRelative(path), content);
    }

    void deleteWorkingFile(const std::string& path) override
    {
        std::string clean = cleanRelative(path);
        files.deleteFile(rootPath + "/" + clean);
        files.deleteEmptyParentFolders(rootPath, clean);
    }

    MyArrayList<std::string> listWorkingFiles() const override
    {
        return files.listFiles(rootPath);
    }
};

#endif
