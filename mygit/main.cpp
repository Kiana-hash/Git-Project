#include <iostream>
#include <string>
#include "Storage/FileManager.h"
#include "Storage/RepositoryStorage.h"
#include "Service/RepositoryService.h"
#include "Service/WorkspaceService.h"
#include "Service/CommitService.h"
#include "Service/HistoryService.h"
#include "Service/BranchService.h"
#include "Service/MergeService.h"
#include "Service/RemoteService.h"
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

    ConsoleView view;

    try
    {
        RepositoryStorage storage(projectFolder);
        RepositoryStorage remoteStorage(projectFolder);    
        Repository repository;
        if (storage.isInitialized())
        {
            storage.loadRepository(repository);
        }

        RepositoryService repositoryService(&storage, &repository);
        WorkspaceService workspaceService(&storage, &repository);
        CommitService commitService(&storage, &repository);
        HistoryService historyService(&repository);
        BranchService branchService(&storage, &repository, &workspaceService);
        MergeService mergeService(&storage, &repository, &workspaceService, &commitService);
        RemoteService remoteService(&storage, &remoteStorage, &repository, &workspaceService);
        CLI cli(&repositoryService, &workspaceService, &commitService,
                &historyService, &branchService, &mergeService, &remoteService, &view);

        cli.run();
    }
    catch (const VcsException& error)
    {
        view.showError(error.what());
        return 1;
    }
    catch (const std::exception& error)
    {
        view.showError(std::string("Unexpected problem: ") + error.what());
        return 1;
    }
    return 0;
}
