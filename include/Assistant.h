#ifndef ASSISTANT_H
#define ASSISTANT_H

#include "AIEngine.h"
#include "CommandParser.h"
#include "ConfigManager.h"
#include "Logger.h"
#include "ReminderManager.h"
#include <string>

class Assistant {
public:
    Assistant();
    void greet();
    bool handle(const std::string& input);
    void checkDueReminders();

private:
    CommandParser parser;
    ConfigManager config;
    Logger logger;
    ReminderManager reminders;
    AIEngine ai;

    void speak(const std::string& text) const;
    void showHelp() const;
    void showAIHelp() const;
    bool openUrl(const std::string& url) const;
    bool openApplication(const std::string& appKey) const;
    void searchGoogle(const std::string& query) const;
    void searchYouTube(const std::string& query) const;
    void searchWikipedia(const std::string& query) const;
    void takeNote() const;
    void showNotes() const;
    void addReminder(const std::string& triggerAt, const std::string& message);
    void showReminders() const;
    void showSystemInfo() const;
    void showBatteryStatus() const;
    void calculate(const std::string& expression) const;
    double evaluateSimpleExpression(const std::string& expression, bool& ok) const;
    bool handleAIRequest(const std::string& request);
    void summarizeNotes() const;
    void showAITasks() const;
    void smartSearch(const std::string& query) const;
    void showAppMatches(const std::string& query) const;
};

#endif
