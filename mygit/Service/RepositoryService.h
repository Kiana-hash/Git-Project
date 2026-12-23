#ifndef REPOSITORY_SERVICE_H
#define REPOSITORY_SERVICE_H

#include <string>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Config.h"
#include "../Exceptions/VcsException.h"

class RepositoryService
{
private:
    IRepositoryStorage* storage;

public:
    RepositoryService(IRepositoryStorage* repositoryStorage)
    {
        storage = repositoryStorage;
    }

    std::string init()
    {
        storage->initialize();     
        return "Initialized empty repository in " + storage->getPath();
    }

    std::string registerUser(const std::string& name, const std::string& email)
    {
        if (!storage->isInitialized())
        {
            throw NotInitializedException("This folder is not a repository. Run \"git init\" first");
        }

        if (name.empty())
        {
            throw ValidationException("The user name cannot be empty");
        }

        if (email.empty() || email.find('@') == std::string::npos)
        {
            throw ValidationException("The email must contain @");
        }

        Config config = storage->loadConfig();
        config.setUser(name, email);
        storage->saveConfig(config);

        return "Author set to " + config.getAuthorText();
    }
};

#endif
