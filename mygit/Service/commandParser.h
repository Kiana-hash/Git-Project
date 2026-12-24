#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <string>
#include "../DataStructures/MyArrayList.h"
#include "../Exceptions/VcsException.h"

class CommandParser
{
public:
    MyArrayList<std::string> parse(const std::string& line) const
    {
        MyArrayList<std::string> tokens;
        std::string current = "";
        bool inQuotes = false;
        bool inWord = false;        

        for (int i = 0; i < (int)line.size(); i++)
        {
            char c = line[i];

            if (c == '"')
            {
                inQuotes = !inQuotes;
                inWord = true;
            }
            else if ((c == ' ' || c == '\t') && !inQuotes)
            {
                if (inWord)
                {
                    tokens.add(current);
                    current = "";
                    inWord = false;
                }
            }
            else
            {
                current += c;
                inWord = true;
            }
        }

        if (inQuotes)
        {
            throw InvalidCommandException("A closing quote is missing: " + line);
        }
        if (inWord)
        {
            tokens.add(current);
        }
        return tokens;
    }
};

#endif
