#ifndef REPOSITORY_STORAGE_H
#define REPOSITORY_STORAGE_H

#include <string>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include "IRepositoryStorage.h"
#include "FileManager.h"
#include "../Core/Config.h"
#include "../Core/Commit.h"
#include "../Core/RefTable.h"
#include "../DataStructures/BranchTree.h"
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

public:
    RepositoryStorage(const std::string& root)
    {
        try
        {
            rootPath = std::filesystem::absolute(root).lexically_normal().generic_string();
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw StorageException("RepositoryStorage: invalid project folder: " + root);
        }

        int length = (int)rootPath.size();
        while (length > 1 && rootPath[length - 1] == '/')
        {
            length--;
        }
        rootPath = rootPath.substr(0, length);

        repoPath = rootPath + "/.mygit";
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
        files.writeFile(repoPath + "/refs/heads/main", "");
        saveConfig(Config());
        files.writeFile(repoPath + "/staging/index", "0\n");
        BranchTree tree;
        tree.addBranch("main", "", "");
        saveBranchTree(tree);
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
        std::ostringstream text;
        text << std::quoted(config.getUserName()) << '\n';
        text << std::quoted(config.getUserEmail()) << '\n';
        text << std::quoted(config.getRemotePath()) << '\n';
        files.writeFile(repoPath + "/config", text.str());
    }

    Config loadConfig() const override
    {
        checkReady();
        std::istringstream text(files.readFile(repoPath + "/config"));
        std::string name, email, remote;
        if (!(text >> std::quoted(name) >> std::quoted(email) >> std::quoted(remote)))
        {
            throw StorageException("RepositoryStorage: invalid config");
        }
        Config config;
        config.setUser(name, email);
        config.setRemotePath(remote);
        return config;
    }

    void saveRef(const std::string& branch, const std::string& commitId) override
    {
        checkReady();
        checkPath(branch);
        if (!commitId.empty())
        {
            checkId(commitId);
        }
        files.writeFile(repoPath + "/refs/heads/" + branch, commitId);
    }

    std::string loadRef(const std::string& branch) const override
    {
        checkReady();
        checkPath(branch);
        if (!files.fileExists(repoPath + "/refs/heads/" + branch))
        {
            throw NotFoundException("Branch not found: " + branch);
        }
        return files.readFile(repoPath + "/refs/heads/" + branch);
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

    void saveBranchTree(const BranchTree& tree) override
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

    BranchTree loadBranchTree() const override
    {
        checkReady();
        std::istringstream text(files.readFile(repoPath + "/refs/branch-tree"));
        int count;
        if (!(text >> count) || count < 0)
        {
            throw StorageException("RepositoryStorage: invalid branch tree");
        }
        BranchTree tree;
        for (int i = 0; i < count; i++)
        {
            std::string name, parent, fork;
            int commitsCount;
            if (!(text >> std::quoted(name) >> std::quoted(parent) >>
                  std::quoted(fork) >> commitsCount) || commitsCount < 0)
            {
                throw StorageException("RepositoryStorage: invalid branch info");
            }
            checkPath(name);
            tree.addBranch(name, parent, fork);
            for (int j = 0; j < commitsCount; j++)
            {
                std::string id;
                if (!(text >> std::quoted(id)))
                {
                    throw StorageException("RepositoryStorage: invalid branch history");
                }
                checkId(id);
                tree.addCommit(name, id);
            }
        }
        return tree;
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

    void saveStagingArea(const StagingArea& staging) override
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

    StagingArea loadStagingArea() const override
    {
        checkReady();
        std::istringstream text(files.readFile(repoPath + "/staging/index"));
        int count;
        if (!(text >> count) || count < 0)
        {
            throw StorageException("RepositoryStorage: invalid staging index");
        }
        StagingArea staging;
        for (int i = 0; i < count; i++)
        {
            std::string path, type, hash;
            if (!(text >> std::quoted(path) >> type >> std::quoted(hash)))
            {
                throw StorageException("RepositoryStorage: invalid staged entry");
            }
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

    Commit loadCommit(const std::string& id) const override
    {
        checkReady();
        std::string folder = commitFolder(id);
        if (!files.fileExists(folder + "/info"))
        {
            throw NotFoundException("Commit not found: " + id);
        }

        std::istringstream text(files.readFile(folder + "/info"));
        std::string hash, parent, author, message;
        long long time;
        int count;
        if (!(text >> std::quoted(hash) >> std::quoted(parent) >>
              std::quoted(author) >> time >> std::quoted(message) >> count) || count < 0 || hash != id)
        {
            throw StorageException("RepositoryStorage: invalid commit info: " + id);
        }
        Commit commit(hash, parent, author, time, message);
        for (int i = 0; i < count; i++)
        {
            std::string path, fileHash, source;
            if (!(text >> std::quoted(path) >> std::quoted(fileHash) >> std::quoted(source)))
            {
                throw StorageException("RepositoryStorage: invalid file entry: " + id);
            }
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
