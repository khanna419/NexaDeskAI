#ifndef LOGGER_H
#define LOGGER_H

#include <string>

class Logger {
public:
    explicit Logger(const std::string& filePath);
    void log(const std::string& level, const std::string& message) const;

private:
    std::string filePath;
};

#endif
