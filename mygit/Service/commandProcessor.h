#ifndef COMMAND_PROCESSOR_H
#define COMMAND_PROCESSOR_H

#include <string>
#include "CommandParser.h"
#include "RepositoryService.h"
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class CommandProcessor
{
private:
    CommandParser parser;
    RepositoryService* repositoryService;

    void requireArguments(int actual, int expected, const std::string& usage) const
    {
        if (actual != expected)
        {
            throw InvalidCommandException("Wrong arguments. Usage: " + usage);
        }
    }

public:
    CommandProcessor(RepositoryService* repository)
    {
        repositoryService = repository;
    }

    std::string execute(const std::string& line)
    {
        MyArrayList<std::string> tokens = parser.parse(line);

        if (tokens.isEmpty())
        {
            return "";
        }
        if (tokens.get(0) != "git")
        {
            throw InvalidCommandException("Unknown command: " + tokens.get(0) + " (type help to see the commands)");
        }
        if (tokens.size() == 1)
        {
            throw InvalidCommandException("Missing command after git (type help to see the commands)");
        }

        std::string command = tokens.get(1);
        int argumentCount = tokens.size() - 2;

        if (command == "init")
        {
            requireArguments(argumentCount, 0, "git init");
            return repositoryService->init();
        }
        if (command == "register")
        {
            requireArguments(argumentCount, 2, "git register <name> <email>");
            return repositoryService->registerUser(tokens.get(2), tokens.get(3));
        }

        throw InvalidCommandException("Unknown git command: " + command + " (type help to see the commands)");
    }
};

#endif
