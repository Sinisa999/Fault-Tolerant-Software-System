#pragma once

#include <cstdio>
#include <string>

#include "controller.hpp"

namespace ftpid 
{

class CsvLogger 
{
public:
    explicit CsvLogger(const std::string& path);
    ~CsvLogger();
    CsvLogger(const CsvLogger&) = delete;
    CsvLogger& operator=(const CsvLogger&) = delete;

    void write(const Sample& sample);
    void close();

private:
    std::string path_;
    std::FILE* file_ = nullptr;
};

void write_text_file(const std::string& path, const std::string& text);

}
