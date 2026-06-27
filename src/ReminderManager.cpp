#include "ReminderManager.h"
#include "Utils.h"
#include <fstream>
#include <sstream>

ReminderManager::ReminderManager(const std::string& filePath) : filePath(filePath), nextId(1) {}

void ReminderManager::load() {
    reminders.clear();
    nextId = 1;
    std::ifstream in(filePath);
    if (!in) return;

    std::string line;
    while (std::getline(in, line)) {
        if (Utils::trim(line).empty()) continue;
        auto parts = Utils::split(line, '|');
        if (parts.size() < 4) continue;
        Reminder r;
        r.id = std::stoi(parts[0]);
        r.triggerAt = parts[1];
        r.done = (parts[2] == "1");
        r.message = parts[3];
        reminders.push_back(r);
        if (r.id >= nextId) nextId = r.id + 1;
    }
}

void ReminderManager::save() const {
    std::ofstream out(filePath, std::ios::trunc);
    for (const auto& r : reminders) {
        out << r.id << '|' << r.triggerAt << '|' << (r.done ? 1 : 0) << '|' << r.message << '\n';
    }
}

int ReminderManager::addReminder(const std::string& triggerAt, const std::string& message) {
    Reminder r{nextId++, triggerAt, message, false};
    reminders.push_back(r);
    save();
    return r.id;
}

std::vector<Reminder> ReminderManager::getDueReminders() {
    std::vector<Reminder> due;
    std::string now = Utils::currentDateTime().substr(0, 16);
    for (const auto& r : reminders) {
        if (!r.done && r.triggerAt <= now) {
            due.push_back(r);
        }
    }
    return due;
}

std::vector<Reminder> ReminderManager::getAll() const {
    return reminders;
}

bool ReminderManager::markDone(int id) {
    for (auto& r : reminders) {
        if (r.id == id) {
            r.done = true;
            save();
            return true;
        }
    }
    return false;
}
