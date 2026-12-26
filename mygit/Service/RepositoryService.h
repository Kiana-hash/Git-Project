#ifndef REPOSITORY_SERVICE_H
#define REPOSITORY_SERVICE_H

#include <string>
#include "../Storage/IRepositoryStorage.h"
#include "../Core/Repository.h"
#include "../Core/Config.h"
#include "../Exceptions/VcsException.h"


class RepositoryService
{
private:
    IRepositoryStorage* storage;       
    Repository* repository;             
public:
    RepositoryService(IRepositoryStorage* repositoryStorage, Repository* repositoryInMemory)
    {
        storage = repositoryStorage;
        repository = repositoryInMemory;
    }

    std::string init()
    {
        storage->initialize();  
        storage->loadRepository(*repository);      
        return "Initialized empty repository in " + storage->getPath();
    }

    std::string registerUser(const std::string& name, const std::string& email)
    {
        repository->requireInitialized();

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
