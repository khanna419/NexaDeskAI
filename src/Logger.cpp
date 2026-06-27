#include "Logger.h"
#include "Utils.h"
#include <fstream>

Logger::Logger(const std::string& filePath) : filePath(filePath) {}

void Logger::log(const std::string& level, const std::string& message) const {
    std::ofstream out(filePath, std::ios::app);
    if (!out) return;
    out << '[' << Utils::currentDateTime() << "] [" << level << "] " << message << '\n';
}
