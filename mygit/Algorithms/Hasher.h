
#ifndef HASHER_H
#define HASHER_H

#include <string>
#include <openssl/sha.h>
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class Hasher
{
public:
  
    std::string sha1(const std::string& data) const
    {
        unsigned char hash[SHA_DIGEST_LENGTH];

        SHA1((const unsigned char*)data.data(), data.size(), hash);

        const char* digits = "0123456789abcdef";
        std::string result = "";

        for (int i = 0; i < SHA_DIGEST_LENGTH; i++)
        {
            result += digits[hash[i] >> 4];
            result += digits[hash[i] & 0x0F];
        }

        return result;
    }


    std::string hashObject(const std::string& type, const std::string& content) const
    {
        std::string header = type + " " + std::to_string(content.size());
        header.push_back('\0');

        return sha1(header + content);
    }

    std::string hashBlob(const std::string& content) const
    {
        return hashObject("blob", content);
    }

    std::string hashCommit(const std::string& parentHash,
                           const MyArrayList<std::string>& paths,
                           const MyArrayList<std::string>& fileHashes,
                           const std::string& author,
                           long long timestamp,
                           const std::string& message) const
    {
        if (paths.size() != fileHashes.size())
        {
            throw VcsException("Hasher: every file path needs exactly one file hash");
        }

        for (int i = 1; i < paths.size(); i++)
        {
            if (!(paths.get(i - 1) < paths.get(i)))
            {
                throw VcsException("Hasher: file paths must be sorted and without duplicates");
            }
        }

        std::string content = "parent " + parentHash + "\n";

        for (int i = 0; i < paths.size(); i++)
        {
            content += "file " + fileHashes.get(i) + " " + paths.get(i) + "\n";
        }

        content += "author " + author + "\n";
        content += "time " + std::to_string(timestamp) + "\n";
        content += "\n";
        content += message;

        return hashObject("commit", content);
    }
};

#endif
