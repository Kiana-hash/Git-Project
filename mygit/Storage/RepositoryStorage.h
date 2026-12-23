#ifndef REPOSITORY_STORAGE_H
#define REPOSITORY_STORAGE_H

#include <string>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include "FileManager.h"
#include "../Core/Config.h"
#include "../Core/Commit.h"
#include "../Core/RefTable.h"
#include "../DataStructures/BranchTree.h"
#include "../Core/StagingArea.h"
#include "../Core/ChangeType.h"
#include "../Exceptions/VcsException.h"

class RepositoryStorage
{
private:
    std::string repoPath;
    FileManager files;

    void checkPath(const std::string& path) const
    {
        std::filesystem::path p(path);
        if (path.empty() || p.is_absolute() || p.has_root_name())
        {
            throw VcsException("RepositoryStorage: invalid path: " + path);
        }
        for (const auto& part : p)
        {
            if (part == ".." || part == ".mygit")
            {
                throw VcsException("RepositoryStorage: invalid path: " + path);
            }
        }
    }

    void checkId(const std::string& id) const
    {
        if (id.empty() || id == "." || id == ".." ||
            id.find('/') != std::string::npos || id.find('\\') != std::string::npos ||
            id.find(':') != std::string::npos)
        {
            throw VcsException("RepositoryStorage: invalid ID: " + id);
        }
    }

    void checkReady() const
    {
        if (!isInitialized())
        {
            throw VcsException("RepositoryStorage: run git init first");
        }
    }

    std::string commitFolder(const std::string& id) const
    {
        checkId(id);
        return repoPath + "/commits/" + id;
    }

public:
    RepositoryStorage(const std::string& root)
    {
        repoPath = (std::filesystem::path(root) / ".mygit").string();
    }

    bool isInitialized() const
    {
        return files.directoryExists(repoPath);
    }

    void initialize()
    {
        if (isInitialized())
        {
            throw VcsException("RepositoryStorage: repository already exists");
        }
        files.createDirectory(repoPath + "/staging/files");
        files.createDirectory(repoPath + "/refs/heads");
        files.createDirectory(repoPath + "/commits");
        files.createDirectory(repoPath + "/pull-requests");
        files.writeFile(repoPath + "/HEAD", "ref: main");
        files.writeFile(repoPath + "/refs/heads/main", "");
        saveConfig(Config());
        files.writeFile(repoPath + "/staging/index", "0\n");
        BranchTree tree;
        tree.addBranch("main", "", "");
        saveBranchTree(tree);
    }

    std::string readHead() const
    {
        checkReady();
        return files.readFile(repoPath + "/HEAD");
    }

    void writeHead(const std::string& head) const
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

    void saveConfig(const Config& config) const
    {
        std::ostringstream text;
        text << std::quoted(config.getUserName()) << '\n';
        text << std::quoted(config.getUserEmail()) << '\n';
        text << std::quoted(config.getRemotePath()) << '\n';
        files.writeFile(repoPath + "/config", text.str());
    }

    Config loadConfig() const
    {
        checkReady();
        std::istringstream text(files.readFile(repoPath + "/config"));
        std::string name, email, remote;
        if (!(text >> std::quoted(name) >> std::quoted(email) >> std::quoted(remote)))
        {
            throw VcsException("RepositoryStorage: invalid config");
        }
        Config config;
        config.setUser(name, email);
        config.setRemotePath(remote);
        return config;
    }

    void saveRef(const std::string& branch, const std::string& commitId) const
    {
        checkReady();
        checkPath(branch);
        if (!commitId.empty())
        {
            checkId(commitId);
        }
        files.writeFile(repoPath + "/refs/heads/" + branch, commitId);
    }

    std::string loadRef(const std::string& branch) const
    {
        checkReady();
        checkPath(branch);
        return files.readFile(repoPath + "/refs/heads/" + branch);
    }

    RefTable loadRefs() const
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

    void saveBranchTree(const BranchTree& tree) const
    {
        checkReady();
        MyArrayList<std::string> names = tree.getBranchNames();
        std::ostringstream text;
        text << names.size() << '\n';
        for (int i = 0; i < names.size(); i++)
        {
            const std::string& name = names.get(i);
            checkPath(name);
            const MyLinkedList<std::string>& commits = tree.getCommits(name);
            text << std::quoted(name) << ' '
                 << std::quoted(tree.getParentName(name)) << ' '
                 << std::quoted(tree.getForkCommitId(name)) << ' '
                 << commits.size() << '\n';
            for (int j = 0; j < commits.size(); j++)
            {
                text << std::quoted(commits.get(j)) << '\n';
            }
        }
        files.writeFile(repoPath + "/refs/branch-tree", text.str());
    }

    BranchTree loadBranchTree() const
    {
        checkReady();
        std::istringstream text(files.readFile(repoPath + "/refs/branch-tree"));
        int count;
        if (!(text >> count) || count < 0)
        {
            throw VcsException("RepositoryStorage: invalid branch tree");
        }
        BranchTree tree;
        for (int i = 0; i < count; i++)
        {
            std::string name, parent, fork;
            int commitsCount;
            if (!(text >> std::quoted(name) >> std::quoted(parent) >>
                  std::quoted(fork) >> commitsCount) || commitsCount < 0)
            {
                throw VcsException("RepositoryStorage: invalid branch info");
            }
            checkPath(name);
            tree.addBranch(name, parent, fork);
            for (int j = 0; j < commitsCount; j++)
            {
                std::string id;
                if (!(text >> std::quoted(id)))
                {
                    throw VcsException("RepositoryStorage: invalid branch history");
                }
                checkId(id);
                tree.addCommit(name, id);
            }
        }
        return tree;
    }

    void saveMergeState(const std::string& content) const
    {
        checkReady();
        files.writeFile(repoPath + "/MERGE_STATE", content);
    }

    std::string loadMergeState() const
    {
        checkReady();
        if (!files.fileExists(repoPath + "/MERGE_STATE"))
        {
            return "";
        }
        return files.readFile(repoPath + "/MERGE_STATE");
    }

    void clearMergeState() const
    {
        checkReady();
        if (files.fileExists(repoPath + "/MERGE_STATE"))
        {
            files.deleteFile(repoPath + "/MERGE_STATE");
        }
    }

    void saveStagingArea(const StagingArea& staging) const
    {
        checkReady();
        MyArrayList<StagedEntry> entries = staging.getEntries();
        std::ostringstream text;
        text << entries.size() << '\n';
        for (int i = 0; i < entries.size(); i++)
        {
            const StagedEntry& e = entries.get(i);
            checkPath(e.getPath());
            text << std::quoted(e.getPath()) << ' '
                 << changeTypeToString(e.getType()) << ' '
                 << std::quoted(e.getHash()) << '\n';
        }
        files.writeFile(repoPath + "/staging/index", text.str());
    }

    StagingArea loadStagingArea() const
    {
        checkReady();
        std::istringstream text(files.readFile(repoPath + "/staging/index"));
        int count;
        if (!(text >> count) || count < 0)
        {
            throw VcsException("RepositoryStorage: invalid staging index");
        }
        StagingArea staging;
        for (int i = 0; i < count; i++)
        {
            std::string path, type, hash;
            if (!(text >> std::quoted(path) >> type >> std::quoted(hash)))
            {
                throw VcsException("RepositoryStorage: invalid staged entry");
            }
            checkPath(path);
            staging.stage(StagedEntry(path, changeTypeFromString(type), hash));
        }
        return staging;
    }

    void saveStagedFile(const std::string& path, const std::string& content) const
    {
        checkReady();
        checkPath(path);
        files.writeFile(repoPath + "/staging/files/" + path, content);
    }

    void clearStaging() const
    {
        checkReady();
        try
        {
            std::filesystem::remove_all(repoPath + "/staging");
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw VcsException("RepositoryStorage: cannot clear staging");
        }
        files.createDirectory(repoPath + "/staging/files");
        files.writeFile(repoPath + "/staging/index", "0\n");
    }

    void saveCommit(const Commit& commit) const
    {
        checkReady();
        std::string folder = commitFolder(commit.getHash());
        if (files.directoryExists(folder))
        {
            throw VcsException("RepositoryStorage: commit already exists");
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
                    throw VcsException("RepositoryStorage: staged copy missing: " + f.getPath());
                }
            }
            else if (!files.fileExists(commitFolder(f.getSourceCommitId()) + "/files/" + f.getPath()))
            {
                throw VcsException("RepositoryStorage: source file missing: " + f.getPath());
            }
        }

        std::ostringstream text;
        text << std::quoted(commit.getHash()) << '\n';
        text << std::quoted(commit.getParentHash()) << '\n';
        text << std::quoted(commit.getAuthor()) << '\n';
        text << commit.getTimestamp() << '\n';
        text << std::quoted(commit.getMessage()) << '\n';
        text << tracked.size() << '\n';
        for (int i = 0; i < tracked.size(); i++)
        {
            const TrackedFile& f = tracked.get(i);
            text << std::quoted(f.getPath()) << ' '
                 << std::quoted(f.getHash()) << ' '
                 << std::quoted(f.getSourceCommitId()) << '\n';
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
        files.writeFile(folder + "/info", text.str());
    }

    Commit loadCommit(const std::string& id) const
    {
        checkReady();
        std::string folder = commitFolder(id);
        std::istringstream text(files.readFile(folder + "/info"));
        std::string hash, parent, author, message;
        long long time;
        int count;
        if (!(text >> std::quoted(hash) >> std::quoted(parent) >>
              std::quoted(author) >> time >> std::quoted(message) >> count) || count < 0 || hash != id)
        {
            throw VcsException("RepositoryStorage: invalid commit info: " + id);
        }
        Commit commit(hash, parent, author, time, message);
        for (int i = 0; i < count; i++)
        {
            std::string path, fileHash, source;
            if (!(text >> std::quoted(path) >> std::quoted(fileHash) >> std::quoted(source)))
            {
                throw VcsException("RepositoryStorage: invalid file entry: " + id);
            }
            checkPath(path);
            checkId(source);
            commit.addFile(TrackedFile(path, fileHash, source));
        }
        return commit;
    }

    std::string readCommittedFile(const std::string& commitId, const std::string& path) const
    {
        checkReady();
        checkPath(path);
        Commit commit = loadCommit(commitId);
        const TrackedFile& tracked = commit.getFile(path);
        return files.readFile(commitFolder(tracked.getSourceCommitId()) + "/files/" + path);
    }
};

#endif
