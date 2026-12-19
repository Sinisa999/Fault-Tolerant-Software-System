#include "csv_logger.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace ftpid {

CsvLogger::CsvLogger(const std::string& path) : path_(path) {
    const auto directory = std::filesystem::path(path).parent_path();
    std::error_code ignored;
    if (!directory.empty()) std::filesystem::create_directories(directory, ignored);
    file_ = std::fopen(path.c_str(), "w");
    if (!file_) throw std::runtime_error("ne mogu da otvorim log '" + path + "'");
    std::fputs("iteration,time_s,setpoint,output,control\n", file_);
}

CsvLogger::~CsvLogger() {
    if (file_) std::fclose(file_);
}

void CsvLogger::write(const Sample& s) {
    std::fprintf(file_, "%llu,%.17g,%.17g,%.17g,%.17g\n",
                 static_cast<unsigned long long>(s.iteration), s.time, s.setpoint, s.output,
                 s.control);
}

void CsvLogger::close() {
    const bool failed = std::ferror(file_) != 0;
    const bool close_failed = std::fclose(file_) != 0;
    file_ = nullptr;
    if (failed || close_failed) throw std::runtime_error("greska pri upisu u '" + path_ + "'");
}

void write_text_file(const std::string& path, const std::string& text) {
    std::ofstream file(path);
    file << text;
    file.close();
    if (!file) throw std::runtime_error("greska pri upisu u '" + path + "'");
}

}
