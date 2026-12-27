#ifndef CHANGE_TYPE_H
#define CHANGE_TYPE_H

#include <string>
#include "../Exceptions/VcsException.h"

enum class ChangeType
{
    ADDED,
    MODIFIED,
    DELETED
};

inline std::string changeTypeToString(ChangeType type)
{
    if (type == ChangeType::ADDED)
    {
        return "ADDED";
    }
    if (type == ChangeType::MODIFIED)
    {
        return "MODIFIED";
    }
    return "DELETED";
}

inline ChangeType changeTypeFromString(const std::string& text)
{
    if (text == "ADDED")
    {
        return ChangeType::ADDED;
    }
    if (text == "MODIFIED")
    {
        return ChangeType::MODIFIED;
    }
    if (text == "DELETED")
    {
        return ChangeType::DELETED;
    }
    throw VcsException("Unknown change type: " + text);
}

#endif
