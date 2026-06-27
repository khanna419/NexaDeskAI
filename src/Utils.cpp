#include "Utils.h"
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <ctime>

namespace Utils {
    std::string trim(const std::string& s) {
        size_t start = 0;
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
            ++start;
        }
        size_t end = s.size();
        while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
            --end;
        }
        return s.substr(start, end - start);
    }

    std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return s;
    }

    bool startsWith(const std::string& text, const std::string& prefix) {
        if (prefix.size() > text.size()) return false;
        return std::equal(prefix.begin(), prefix.end(), text.begin());
    }

    bool contains(const std::string& text, const std::string& key) {
        return text.find(key) != std::string::npos;
    }

    std::vector<std::string> split(const std::string& s, char delimiter) {
        std::vector<std::string> parts;
        std::stringstream ss(s);
        std::string item;
        while (std::getline(ss, item, delimiter)) {
            parts.push_back(item);
        }
        return parts;
    }

    std::string join(const std::vector<std::string>& parts, const std::string& separator) {
        std::ostringstream out;
        for (size_t i = 0; i < parts.size(); ++i) {
            out << parts[i];
            if (i + 1 < parts.size()) out << separator;
        }
        return out.str();
    }

    std::string currentDateTime() {
        std::time_t now = std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        local = *std::localtime(&now);
#endif
        std::ostringstream out;
        out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
        return out.str();
    }

    std::string currentTime() {
        std::time_t now = std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        local = *std::localtime(&now);
#endif
        std::ostringstream out;
        out << std::put_time(&local, "%H:%M:%S");
        return out.str();
    }

    std::string currentDate() {
        std::time_t now = std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        local = *std::localtime(&now);
#endif
        std::ostringstream out;
        out << std::put_time(&local, "%Y-%m-%d");
        return out.str();
    }

    std::string urlEncode(const std::string& input) {
        std::ostringstream escaped;
        escaped.fill('0');
        escaped << std::hex;
        for (unsigned char c : input) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                escaped << c;
            } else if (c == ' ') {
                escaped << '+';
            } else {
                escaped << '%' << std::uppercase << std::setw(2) << int(c) << std::nouppercase;
            }
        }
        return escaped.str();
    }
}
