#include "ConfigManager.h"
#include "Utils.h"
#include <fstream>

ConfigManager::ConfigManager(const std::string& filePath) : filePath(filePath) {}

bool ConfigManager::load() {
    data.clear();
    std::ifstream in(filePath);
    if (!in) return false;

    std::string line;
    while (std::getline(in, line)) {
        line = Utils::trim(line);
        if (line.empty() || line[0] == '#') continue;
        auto pos = line.find('=');
        if (pos == std::string::npos) continue;
        std::string key = Utils::trim(line.substr(0, pos));
        std::string value = Utils::trim(line.substr(pos + 1));
        if (!key.empty()) data[key] = value;
    }
    return true;
}

std::string ConfigManager::get(const std::string& key, const std::string& defaultValue) const {
    auto it = data.find(key);
    if (it == data.end()) return defaultValue;
    return it->second;
}

const std::unordered_map<std::string, std::string>& ConfigManager::all() const {
    return data;
}
