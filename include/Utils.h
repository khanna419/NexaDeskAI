#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

namespace Utils {
    std::string trim(const std::string& s);
    std::string toLower(std::string s);
    bool startsWith(const std::string& text, const std::string& prefix);
    bool contains(const std::string& text, const std::string& key);
    std::vector<std::string> split(const std::string& s, char delimiter);
    std::string join(const std::vector<std::string>& parts, const std::string& separator);
    std::string currentDateTime();
    std::string currentTime();
    std::string currentDate();
    std::string urlEncode(const std::string& input);
}

#endif
