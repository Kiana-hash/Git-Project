#ifndef DATA_STRUCTURE_EXCEPTION_H
#define DATA_STRUCTURE_EXCEPTION_H

#include <string>
#include "VcsException.h"

class DataStructureException : public VcsException {
public:
    DataStructureException(const std::string& msg) : VcsException(msg) {
    }
    
};

#endif
