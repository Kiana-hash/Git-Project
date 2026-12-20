#ifndef VCS_EXCEPTION_H
#define VCS_EXCEPTION_H

#include <exception>
#include <string>

class VcsException : public std::exception
{
private:
    std::string message;  

public:

    VcsException(const std::string& msg)
    {
        message = msg;
    }

   const char* what() const noexcept override
    {
        return message.c_str();
    }

};

class NotFoundException : public VcsException
{
public:
    NotFoundException(const std::string& msg) : VcsException(msg)
    {
    }
};

#endif
