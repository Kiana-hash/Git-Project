#ifndef CONSOLE_VIEW_H
#define CONSOLE_VIEW_H

#include <string>
#include <iostream>

class ConsoleView
{
public:
    void showPrompt()
    {
        std::cout << "> ";
    }

    bool readLine(std::string& line)
    {
        if (std::getline(std::cin, line))
        {
            return true;
        }
        return false;
    }

    void showLine(const std::string& text)
    {
        std::cout << text << std::endl;
    }

    void showError(const std::string& text)
    {
        std::cout << "Error: " << text << std::endl;
    }
};

#endif
