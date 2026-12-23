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
        return std::filesystem::is_regular_file(path);
    }

    bool directoryExists(const std::string& path) const
    {
        return std::filesystem::is_directory(path);
    }

    void createDirectory(const std::string& path) const
    {
        try
        {
            std::filesystem::create_directories(path);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw VcsException("FileManager: cannot create directory: " + path);
        }
    }

    std::string readFile(const std::string& path) const
    {
        std::ifstream file(path, std::ios::binary);

        if (!file.is_open())
        {
            throw VcsException("FileManager: cannot open file: " + path);
        }

        std::string content = "";
        char ch;

        while (file.get(ch))
        {
            content += ch;
        }

        if (file.bad())
        {
            throw VcsException("FileManager: cannot read file: " + path);
        }

        return content;
    }

    void writeFile(const std::string& path, const std::string& content) const
    {
        std::filesystem::path filePath(path);

        if (!filePath.parent_path().empty())
        {
            createDirectory(filePath.parent_path().string());
        }

        std::ofstream file(path, std::ios::binary | std::ios::trunc);

        if (!file.is_open())
        {
            throw VcsException("FileManager: cannot open file for writing: " + path);
        }

        for (size_t i = 0; i < content.size(); i++)
        {
            file.put(content[i]);
        }

        file.close();

        if (!file)
        {
            throw VcsException("FileManager: cannot write file: " + path);
        }
    }

    void deleteFile(const std::string& path) const
    {
        try
        {
            if (!std::filesystem::is_regular_file(path) || !std::filesystem::remove(path))
            {
                throw VcsException("FileManager: file not found: " + path);
            }
        }
        catch (const std::filesystem::filesystem_error&)
        {
            throw VcsException("FileManager: cannot delete file: " + path);
        }
    }

    void copyFile(const std::string& source, const std::string& destination) const
    {
        if (!fileExists(source))
        {
            throw VcsException("FileManager: file not found: " + source);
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
            throw VcsException("FileManager: cannot copy file: " + source);
        }
    }

    MyArrayList<std::string> listFiles(const std::string& directory) const
    {
        if (!directoryExists(directory))
        {
            throw VcsException("FileManager: directory not found: " + directory);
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
            throw VcsException("FileManager: cannot list files in: " + directory);
        }

        return files;
    }
};

#endif
