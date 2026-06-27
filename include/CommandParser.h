#ifndef COMMANDPARSER_H
#define COMMANDPARSER_H

#include <string>

enum class Intent {
    HELP,
    EXIT_APP,
    SHOW_TIME,
    SHOW_DATE,
    OPEN_SITE,
    OPEN_APP,
    GOOGLE_SEARCH,
    YOUTUBE_SEARCH,
    WIKIPEDIA_SEARCH,
    TAKE_NOTE,
    SHOW_NOTES,
    ADD_REMINDER,
    SHOW_REMINDERS,
    SYSTEM_INFO,
    BATTERY_STATUS,
    CALCULATE,
    AI_ASSIST,
    AI_HELP,
    AI_TASKS,
    SUMMARIZE_NOTES,
    SMART_SEARCH,
    APP_SEARCH,
    UNKNOWN
};

struct ParsedCommand {
    Intent intent = Intent::UNKNOWN;
    std::string arg1;
    std::string arg2;
    std::string raw;
};

class CommandParser {
public:
    ParsedCommand parse(const std::string& input) const;
};

#endif
