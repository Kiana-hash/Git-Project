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

public:
    std::string buildConflictText(const std::string& ours, const std::string& theirs) const
    {
        return "<<<<<<< ours\n" + withLineBreak(ours)
             + "=======\n" + withLineBreak(theirs)
             + ">>>>>>> theirs\n";
    }
};

#endif
