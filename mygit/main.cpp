#include <iostream>
#include <string>
#include "Storage/FileManager.h"
#include "Storage/RepositoryStorage.h"
#include "Service/RepositoryService.h"
#include "Service/WorkspaceService.h"
#include "Service/CommitService.h"
#include "Core/Repository.h"
#include "View/ConsoleView.h"
#include "View/CLI.h"

int main(int argc, char* argv[])
{
    std::string projectFolder = ".";
    if (argc >= 2)
    {
        projectFolder = argv[1];
    }

    FileManager fileManager;
    if (!fileManager.directoryExists(projectFolder))
    {
        std::cout << "Error: the folder does not exist: " << projectFolder << std::endl;
        return 1;
    }

    RepositoryStorage storage(projectFolder);

    Repository repository;
    if (storage.isInitialized())
    {
        try
        {
            storage.loadRepository(repository);
        }
        catch (const VcsException& error)
        {
            std::cout << "Error: cannot load the repository: " << error.what() << std::endl;
            return 1;
        }
    }

    RepositoryService repositoryService(&storage, &repository);
    WorkspaceService workspaceService(&storage, &repository);
    CommitService commitService(&storage, &repository);
    ConsoleView view;
    CLI cli(&repositoryService, &workspaceService, &commitService, &view);

    cli.run();
    return 0;
}
