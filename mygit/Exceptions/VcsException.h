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

class InvalidPathException : public VcsException
{
public:
    InvalidPathException(const std::string& msg) : VcsException(msg)
    {
    }
};

class StorageException : public VcsException
{
public:
    StorageException(const std::string& msg) : VcsException(msg)
    {
    }
};

class NotInitializedException : public VcsException
{
public:
    NotInitializedException(const std::string& msg) : VcsException(msg)
    {
    }
};

class AlreadyInitializedException : public VcsException
{
public:
    AlreadyInitializedException(const std::string& msg) : VcsException(msg)
    {
    }
};

class ValidationException : public VcsException
{
public:
    ValidationException(const std::string& msg) : VcsException(msg)
    {
    }
};

class InvalidCommandException : public VcsException
{
public:
    InvalidCommandException(const std::string& msg) : VcsException(msg)
    {
    }
};

class NothingToCommitException : public VcsException
{
public:
    NothingToCommitException(const std::string& msg) : VcsException(msg)
    {
    }
};

class NotRegisteredException : public VcsException
{
public:
    NotRegisteredException(const std::string& msg) : VcsException(msg)
    {
    }
};

class DetachedHeadException : public VcsException
{
public:
    DetachedHeadException(const std::string& msg) : VcsException(msg)
    {
    }
};

class MergeInProgressException : public VcsException
{
public:
    MergeInProgressException(const std::string& msg) : VcsException(msg)
    {
    }
};

#endif
