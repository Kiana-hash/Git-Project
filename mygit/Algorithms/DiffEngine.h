#ifndef DIFF_ENGINE_H
#define DIFF_ENGINE_H

#include <string>

class DiffEngine
{
private:
    std::string withLineBreak(const std::string& text) const
    {
        if (!text.empty() && text[text.size() - 1] != '\n')
        {
            return text + "\n";
        }
        return text;
    }

    bool isMarker(const std::string& line) const
    {
        return line == "<<<<<<< ours" || line == "=======" || line == ">>>>>>> theirs";
    }

public:
    bool hasConflictMarkers(const std::string& text) const
    {
        std::string line = "";
        for (int i = 0; i < (int)text.size(); i++)
        {
            if (text[i] == '\n')
            {
                if (isMarker(line))
                {
                    return true;
                }
                line = "";
            }
            else if (text[i] != '\r')    
            {
                line += text[i];
            }
        }
        return isMarker(line);          
    }

    std::string buildConflictText(const std::string& ours, const std::string& theirs) const
    {
        return "<<<<<<< ours\n" + withLineBreak(ours)
             + "=======\n" + withLineBreak(theirs)
             + ">>>>>>> theirs\n";
    }
};

#endif
