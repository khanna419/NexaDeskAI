#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <string>
#include <unordered_map>

class ConfigManager {
public:
    explicit ConfigManager(const std::string& filePath);
    bool load();
    std::string get(const std::string& key, const std::string& defaultValue = "") const;
    const std::unordered_map<std::string, std::string>& all() const;

private:
    std::string filePath;
    std::unordered_map<std::string, std::string> data;
};

#endif
