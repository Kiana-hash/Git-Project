#ifndef CLI_H
#define CLI_H

#include <string>
#include <exception>
#include "ConsoleView.h"
#include "../Service/CommandProcessor.h"
#include "../Exceptions/VcsException.h"

class CLI
{
private:
    CommandProcessor* processor;
    ConsoleView* view;

    std::string trim(const std::string& text) const
    {
        int start = 0;
        int end = (int)text.size();

        while (start < end && (text[start] == ' ' || text[start] == '\t' ))
        {
            start++;
        }
        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ))
        {
            end--;
        }
        return text.substr(start, end - start);
    }

    std::string helpText() const
    {
        return "Commands:\n"
               "  git init                        Create a repository in this folder\n"
               "  git register <name> <email>     Set the author (use \"\" around a name with spaces)\n"
               "  help                            Show this list\n"
               "  exit                            Leave the program";
    }

public:
    CLI(CommandProcessor* commandProcessor, ConsoleView* consoleView)
    {
        processor = commandProcessor;
        view = consoleView;
    }

    void run()
    {
        while (true)
        {
            view->showPrompt();

            std::string line;
            if (!view->readLine(line))
            {
                break;                
            }

            line = trim(line);
            if (line.empty())
            {
                continue;
            }
            if (line == "exit")
            {
                break;
            }
            if (line == "help")
            {
                view->showLine(helpText());
                continue;
            }

            try
            {
                std::string result = processor->execute(line);
                if (!result.empty())
                {
                    view->showLine(result);
                }
            }
            catch (const VcsException& error)     
            {
                view->showError(error.what());
            }
            catch (const std::exception& error)     
            {
                view->showError(std::string("Unexpected problem: ") + error.what());
            }
        }
    }
};

#endif
