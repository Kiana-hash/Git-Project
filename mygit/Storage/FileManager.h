#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
#include <fstream>
#include <filesystem>
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"


class FileManager
{
public:
    bool fileExists(const std::string& path) const
    {
        try
        {
            return std::filesystem::is_regular_file(path);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            return false;
        }
    }

    bool directoryExists(const std::string& path) const
    {
        try
        {
            return std::filesystem::is_directory(path);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            return false;
        }
    }

    bool isMissingOrEmpty(const std::string& path) const
    {
        try
        {
            if (!std::filesystem::exists(path))
            {
                return true;
            }
            return std::filesystem::is_directory(path) && std::filesystem::is_empty(path);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            return false;
        }
    }

    void createDirectory(const std::string& path)
    {
        try
        {
            std::filesystem::create_directories(path);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw StorageException("FileManager: cannot create directory: " + path);
        }
    }

    std::string readFile(const std::string& path) const
    {
        if (!fileExists(path))
        {
            throw NotFoundException("FileManager: file not found: " + path);
        }

        std::ifstream file(path, std::ios::binary);

        if (!file.is_open())
        {
            throw StorageException("FileManager: cannot open file: " + path);
        }

        std::string content = "";
        char ch;

        while (file.get(ch))
        {
            content += ch;
        }

        if (file.bad())
        {
            throw StorageException("FileManager: cannot read file: " + path);
        }

        return content;
    }

    MyArrayList<std::string> readLines(const std::string& path) const
    {
        if (!fileExists(path))
        {
            throw NotFoundException("FileManager: file not found: " + path);
        }

        std::ifstream file(path);

        if (!file.is_open())
        {
            throw StorageException("FileManager: cannot open file: " + path);
        }

        MyArrayList<std::string> lines;
        std::string line;

        while (std::getline(file, line))  
        {
            lines.add(line);
        }

        return lines;
    }

    void writeFile(const std::string& path, const std::string& content)
    {
        std::filesystem::path filePath(path);

        if (!filePath.parent_path().empty())
        {
            createDirectory(filePath.parent_path().string());
        }

        std::ofstream file(path, std::ios::binary | std::ios::trunc);

        if (!file.is_open())
        {
            throw StorageException("FileManager: cannot open file for writing: " + path);
        }

        file << content;

        file.close();

        if (!file)
        {
            throw StorageException("FileManager: cannot write file: " + path);
        }
    }

    void deleteFile(const std::string& path)
    {
        if (!fileExists(path))
        {
            throw NotFoundException("FileManager: file not found: " + path);
        }

        try
        {
            std::filesystem::remove(path);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw StorageException("FileManager: cannot delete file: " + path);
        }
    }

    void deleteDirectory(const std::string& path)
    {
        try
        {
            std::filesystem::remove_all(path);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw StorageException("FileManager: cannot delete directory: " + path);
        }
    }

    void deleteEmptyParentFolders(const std::string& rootFolder, const std::string& relativePath)
    {
        std::string folder = relativePath;

        while (true)
        {
            int slash = -1;
            for (int i = (int)folder.size() - 1; i >= 0; i--)
            {
                if (folder[i] == '/')
                {
                    slash = i;
                    break;
                }
            }
            if (slash == -1)
            {
                break;                         
            }

            folder = folder.substr(0, slash);     
            std::string fullFolder = rootFolder + "/" + folder;

            try
            {
                if (!std::filesystem::is_empty(fullFolder))
                {
                    break;                          
                }
                std::filesystem::remove(fullFolder);
            }
            catch (const std::filesystem::filesystem_error&)
            {
                break;
            }
        }
    }

    void copyFile(const std::string& source, const std::string& destination)
    {
        if (!fileExists(source))
        {
            throw NotFoundException("FileManager: file not found: " + source);
        }

        std::filesystem::path destPath(destination);

        if (!destPath.parent_path().empty())
        {
            createDirectory(destPath.parent_path().string());
        }

        try
        {
            std::filesystem::copy_file(source, destination,
                std::filesystem::copy_options::overwrite_existing);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw StorageException("FileManager: cannot copy file: " + source);
        }
    }

    MyArrayList<std::string> listFiles(const std::string& directory) const
    {
        if (!directoryExists(directory))
        {
            throw NotFoundException("FileManager: directory not found: " + directory);
        }

        MyArrayList<std::string> files;

        try
        {
            std::filesystem::recursive_directory_iterator it(directory);
            std::filesystem::recursive_directory_iterator end;

            while (it != end)
            {
                if (it->is_directory() && it->path().filename() == ".mygit")
                {
                    it.disable_recursion_pending();
                }
                else if (it->is_regular_file())
                {
                    std::string path = it->path().lexically_relative(directory).generic_string();
                    files.add(path);
                }

                ++it;
            }
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw StorageException("FileManager: cannot list files in: " + directory);
        }

        return files;
    }
};

#endif
