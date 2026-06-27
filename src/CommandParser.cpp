#include "CommandParser.h"
#include "Utils.h"

ParsedCommand CommandParser::parse(const std::string& input) const {
    ParsedCommand cmd;
    cmd.raw = input;
    std::string text = Utils::toLower(Utils::trim(input));

    if (text == "help") {
        cmd.intent = Intent::HELP;
    } else if (text == "exit" || text == "quit") {
        cmd.intent = Intent::EXIT_APP;
    } else if (text == "time" || text == "what is the time") {
        cmd.intent = Intent::SHOW_TIME;
    } else if (text == "date" || text == "what is the date") {
        cmd.intent = Intent::SHOW_DATE;
    } else if (Utils::startsWith(text, "open site ")) {
        cmd.intent = Intent::OPEN_SITE;
        cmd.arg1 = Utils::trim(text.substr(10));
    } else if (Utils::startsWith(text, "open app ")) {
        cmd.intent = Intent::OPEN_APP;
        cmd.arg1 = Utils::trim(text.substr(9));
    } else if (Utils::startsWith(text, "google ")) {
        cmd.intent = Intent::GOOGLE_SEARCH;
        cmd.arg1 = Utils::trim(text.substr(7));
    } else if (Utils::startsWith(text, "youtube ")) {
        cmd.intent = Intent::YOUTUBE_SEARCH;
        cmd.arg1 = Utils::trim(text.substr(8));
    } else if (Utils::startsWith(text, "wiki ")) {
        cmd.intent = Intent::WIKIPEDIA_SEARCH;
        cmd.arg1 = Utils::trim(text.substr(5));
    } else if (text == "take note") {
        cmd.intent = Intent::TAKE_NOTE;
    } else if (text == "show notes") {
        cmd.intent = Intent::SHOW_NOTES;
    } else if (Utils::startsWith(text, "remind me ")) {
        // format: remind me YYYY-MM-DD HH:MM | message
        cmd.intent = Intent::ADD_REMINDER;
        std::string payload = Utils::trim(text.substr(10));
        auto parts = Utils::split(payload, '|');
        if (parts.size() >= 2) {
            cmd.arg1 = Utils::trim(parts[0]);
            cmd.arg2 = Utils::trim(parts[1]);
        }
    } else if (text == "show reminders") {
        cmd.intent = Intent::SHOW_REMINDERS;
    } else if (text == "system info") {
        cmd.intent = Intent::SYSTEM_INFO;
    } else if (text == "battery") {
        cmd.intent = Intent::BATTERY_STATUS;
    } else if (Utils::startsWith(text, "calc ")) {
        cmd.intent = Intent::CALCULATE;
        cmd.arg1 = Utils::trim(text.substr(5));
    } else if (Utils::startsWith(text, "search apps ")) {
        cmd.intent = Intent::APP_SEARCH;
        cmd.arg1 = Utils::trim(text.substr(12));
    } else if (Utils::startsWith(text, "apps ")) {
        cmd.intent = Intent::APP_SEARCH;
        cmd.arg1 = Utils::trim(text.substr(5));
    } else if (text == "apps" || text == "ai apps") {
        cmd.intent = Intent::APP_SEARCH;
    } else if (Utils::startsWith(text, "search ")) {
        cmd.intent = Intent::SMART_SEARCH;
        cmd.arg1 = Utils::trim(text.substr(7));
    } else if (Utils::startsWith(text, "ai search ")) {
        cmd.intent = Intent::SMART_SEARCH;
        cmd.arg1 = Utils::trim(text.substr(10));
    } else if (text == "ai help") {
        cmd.intent = Intent::AI_HELP;
    } else if (text == "ai tasks") {
        cmd.intent = Intent::AI_TASKS;
    } else if (text == "summarize notes" || text == "summary notes" || text == "ai summarize notes") {
        cmd.intent = Intent::SUMMARIZE_NOTES;
    } else if (Utils::startsWith(text, "ai ")) {
        cmd.intent = Intent::AI_ASSIST;
        cmd.arg1 = Utils::trim(text.substr(3));
    } else if (Utils::startsWith(text, "smart ")) {
        cmd.intent = Intent::AI_ASSIST;
        cmd.arg1 = Utils::trim(text.substr(6));
    } else {
        cmd.intent = Intent::UNKNOWN;
    }

    return cmd;
}
