#ifndef MERGE_STATE_H
#define MERGE_STATE_H

#include <string>
#include "Conflict.h"
#include "../DataStructures/MyArrayList.h"

class MergeState
{
private:
    std::string sourceBranch;
    std::string baseId;
    std::string sourceId;
    MyArrayList<Conflict> conflicts;

    static std::string nextLine(const std::string& text, int& position)
    {
        std::string line = "";
        while (position < (int)text.size() && text[position] != '\n')
        {
            line += text[position];
            position++;
        }
        position++;                
        return line;
    }

public:
    MergeState()
    {
    }

    MergeState(const std::string& branch, const std::string& base, const std::string& source)
    {
        sourceBranch = branch;
        baseId = base;
        sourceId = source;
    }

    const std::string& getSourceBranch() const
    {
        return sourceBranch;
    }

    const std::string& getBaseId() const
    {
        return baseId;
    }

    const std::string& getSourceId() const
    {
        return sourceId;
    }

    const MyArrayList<Conflict>& getConflicts() const
    {
        return conflicts;
    }

    void addConflict(const Conflict& conflict)
    {
        conflicts.add(conflict);
    }

    int findConflict(const std::string& path) const
    {
        for (int i = 0; i < conflicts.size(); i++)
        {
            if (conflicts.get(i).getPath() == path)
            {
                return i;
            }
        }
        return -1;
    }

    void removeConflict(int index)
    {
        conflicts.removeAt(index);
    }

    std::string toText() const
    {
        std::string text = sourceBranch + "\n" + baseId + "\n" + sourceId + "\n";
        for (int i = 0; i < conflicts.size(); i++)
        {
            const Conflict& c = conflicts.get(i);
            text += c.getPath() + "\n" + c.getOursHash() + "\n" + c.getTheirsHash() + "\n";
        }
        return text;
    }

    static MergeState fromText(const std::string& text)
    {
        int position = 0;
        std::string branch = nextLine(text, position);
        std::string base = nextLine(text, position);
        std::string source = nextLine(text, position);
        MergeState state(branch, base, source);

        while (position < (int)text.size())
        {
            std::string path = nextLine(text, position);
            std::string ours = nextLine(text, position);
            std::string theirs = nextLine(text, position);
            state.addConflict(Conflict(path, ours, theirs));
        }
        return state;
    }

    static std::string inProgressMessage(const std::string& text)
    {
        MergeState state = fromText(text);
        std::string message = "A merge is in progress (use git conflict resolve, or git merge --abort). Conflicted files:";
        for (int i = 0; i < state.conflicts.size(); i++)
        {
            message += "\n    " + state.conflicts.get(i).getPath();
        }
        return message;
    }
};

#endif
