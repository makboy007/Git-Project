#ifndef VCS_EXCEPTION_H
#define VCS_EXCEPTION_H

#include <exception>
#include <string>

class VcsException : public std::exception {
private:
    std::string message;
public:
    explicit VcsException(const std::string& message) : message(message) {}
    const char* what() const noexcept override { return message.c_str(); }
};

class RepositoryException : public VcsException {
public:
    explicit RepositoryException(const std::string& message) : VcsException(message) {}
};

class InvalidArgumentException : public VcsException {
public:
    explicit InvalidArgumentException(const std::string& message) : VcsException(message) {}
};

class WorkingTreeException : public VcsException {
public:
    explicit WorkingTreeException(const std::string& message) : VcsException(message) {}
};

class CommitException : public VcsException {
public:
    explicit CommitException(const std::string& message) : VcsException(message) {}
};

class StorageException : public VcsException {
public:
    explicit StorageException(const std::string& message) : VcsException(message) {}
};

class MergeException : public VcsException {
public:
    explicit MergeException(const std::string& message) : VcsException(message) {}
};

class RemoteException : public VcsException {
public:
    explicit RemoteException(const std::string& message) : VcsException(message) {}
};

#endif
