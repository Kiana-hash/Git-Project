#include <iostream>
#include <string>
#include "Storage/FileManager.h"
#include "Storage/RepositoryStorage.h"
#include "Service/RepositoryService.h"
#include "Service/CommandProcessor.h"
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
    RepositoryService repositoryService(&storage);
    CommandProcessor processor(&repositoryService);
    ConsoleView view;
    CLI cli(&processor, &view);

    cli.run();
    return 0;
}
