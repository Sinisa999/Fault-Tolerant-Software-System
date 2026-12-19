#pragma once

#include <stdexcept>

namespace ftpid
{

class SafeStop : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

}
