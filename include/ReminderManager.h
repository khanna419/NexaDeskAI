#ifndef REMINDERMANAGER_H
#define REMINDERMANAGER_H

#include <string>
#include <vector>

struct Reminder {
    int id;
    std::string message;
    std::string triggerAt; // YYYY-MM-DD HH:MM
    bool done;
};

class ReminderManager {
public:
    explicit ReminderManager(const std::string& filePath);
    void load();
    void save() const;
    int addReminder(const std::string& triggerAt, const std::string& message);
    std::vector<Reminder> getDueReminders();
    std::vector<Reminder> getAll() const;
    bool markDone(int id);

private:
    std::string filePath;
    std::vector<Reminder> reminders;
    int nextId;
};

#endif
