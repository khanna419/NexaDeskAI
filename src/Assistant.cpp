#include "Assistant.h"
#include "Utils.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <regex>
#include <sstream>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

namespace {
    struct AppCandidate {
        std::string name;
        std::string target;
        int score = 0;
    };

    struct SearchResult {
        std::string source;
        std::string text;
        int score = 0;
    };

    std::string normalizeText(const std::string& text) {
        std::string out;
        bool lastWasSpace = true;
        for (unsigned char c : text) {
            if (std::isalnum(c)) {
                out.push_back(static_cast<char>(std::tolower(c)));
                lastWasSpace = false;
            } else if (!lastWasSpace) {
                out.push_back(' ');
                lastWasSpace = true;
            }
        }
        return Utils::trim(out);
    }

    std::vector<std::string> wordsOf(const std::string& text) {
        std::vector<std::string> words;
        std::stringstream ss(normalizeText(text));
        std::string word;
        while (ss >> word) {
            words.push_back(word);
        }
        return words;
    }

    std::string acronymOf(const std::string& text) {
        std::string acronym;
        for (const auto& word : wordsOf(text)) {
            if (!word.empty()) acronym.push_back(word[0]);
        }
        return acronym;
    }

    int scoreNameMatch(const std::string& query, const std::string& name) {
        std::string q = normalizeText(query);
        std::string n = normalizeText(name);
        if (q.empty() || n.empty()) return 0;
        if (q == n) return 100;
        if (n.find(q) != std::string::npos) return 92;
        if (n.size() >= 3 && q.find(n) != std::string::npos) return 85;
        if (q == acronymOf(n)) return 88;

        int score = 0;
        auto qWords = wordsOf(q);
        std::string acronym = acronymOf(n);
        for (const auto& word : qWords) {
            if (word.size() <= 1) continue;
            if (word.size() <= 3 && acronym.find(word) == 0) {
                score += 30;
                continue;
            }
            if (n.find(word) != std::string::npos) score += 25;
        }
        return std::min(score, 84);
    }

    std::vector<std::pair<std::string, std::string>> knownAppAliases() {
        return {
            {"notepad", "notepad"},
            {"calculator", "calc"},
            {"calc", "calc"},
            {"chrome", "chrome"},
            {"google chrome", "chrome"},
            {"edge", "msedge"},
            {"microsoft edge", "msedge"},
            {"vs code", "code"},
            {"vscode", "code"},
            {"visual studio code", "code"},
            {"visual studio", "devenv"},
            {"spotify", "spotify"},
            {"paint", "mspaint"},
            {"file explorer", "explorer"},
            {"explorer", "explorer"},
            {"terminal", "wt"},
            {"windows terminal", "wt"},
            {"powershell", "powershell"},
            {"cmd", "cmd"},
            {"command prompt", "cmd"},
            {"settings", "ms-settings:"}
        };
    }

    void addCandidate(std::vector<AppCandidate>& candidates, const std::string& name, const std::string& target, int score) {
        if (score <= 0 || target.empty()) return;
        score = std::min(score, 100);
        for (auto& existing : candidates) {
            if (normalizeText(existing.name) == normalizeText(name) || existing.target == target) {
                existing.score = std::max(existing.score, score);
                return;
            }
        }
        candidates.push_back({name, target, score});
    }

    void addConfiguredApps(const ConfigManager& config, const std::string& query, std::vector<AppCandidate>& candidates) {
        for (const auto& entry : config.all()) {
            const std::string prefix = "app.";
            if (entry.first.find(prefix) != 0) continue;
            std::string name = entry.first.substr(prefix.size());
            int baseScore = query.empty() ? 70 : scoreNameMatch(query, name);
            if (baseScore > 0) {
                addCandidate(candidates, name, entry.second, std::min(baseScore + 8, 100));
            }
        }
    }

    void addKnownApps(const std::string& query, std::vector<AppCandidate>& candidates) {
        for (const auto& alias : knownAppAliases()) {
            int score = query.empty() ? 65 : scoreNameMatch(query, alias.first);
            addCandidate(candidates, alias.first, alias.second, score);
        }
    }

    void addStartMenuApps(const std::string& query, std::vector<AppCandidate>& candidates) {
#ifdef _WIN32
        if (Utils::trim(query).empty()) return;

        std::vector<std::filesystem::path> roots = {
            "C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs"
        };

        if (const char* appData = std::getenv("APPDATA")) {
            roots.push_back(std::filesystem::path(appData) / "Microsoft\\Windows\\Start Menu\\Programs");
        }

        for (const auto& root : roots) {
            std::error_code ec;
            if (!std::filesystem::exists(root, ec)) continue;

            std::filesystem::recursive_directory_iterator it(
                root,
                std::filesystem::directory_options::skip_permission_denied,
                ec
            );
            std::filesystem::recursive_directory_iterator end;

            while (!ec && it != end) {
                const auto path = it->path();
                std::string extension = Utils::toLower(path.extension().string());
                if (extension == ".lnk" || extension == ".exe" || extension == ".url") {
                    std::string name = path.stem().string();
                    int score = scoreNameMatch(query, name);
                    addCandidate(candidates, name, path.string(), score);
                }
                it.increment(ec);
                if (ec) ec.clear();
            }
        }
#else
        (void)query;
        (void)candidates;
#endif
    }

    std::vector<AppCandidate> buildAppCandidates(const ConfigManager& config, const std::string& query) {
        std::vector<AppCandidate> candidates;
        addConfiguredApps(config, query, candidates);
        addKnownApps(query, candidates);
        addStartMenuApps(query, candidates);

        std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
            if (a.score == b.score) return a.name < b.name;
            return a.score > b.score;
        });
        return candidates;
    }

    bool launchTarget(const std::string& target) {
#ifdef _WIN32
        auto result = reinterpret_cast<intptr_t>(ShellExecuteA(nullptr, "open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
        return result > 32;
#else
        std::string cmd = target + " &";
        return std::system(cmd.c_str()) == 0;
#endif
    }

    int scoreSearchLine(const std::string& query, const std::string& line) {
        std::string q = normalizeText(query);
        std::string l = normalizeText(line);
        if (q.empty() || l.empty()) return 0;

        int score = 0;
        if (l.find(q) != std::string::npos) score += 80;
        for (const auto& word : wordsOf(q)) {
            if (word.size() < 3) continue;
            if (l.find(word) != std::string::npos) score += 15;
        }
        return score;
    }

    std::string shorten(const std::string& text, std::size_t maxLength = 150) {
        std::string compact = std::regex_replace(Utils::trim(text), std::regex("\\s+"), " ");
        if (compact.size() <= maxLength) return compact;
        return compact.substr(0, maxLength - 3) + "...";
    }
}

Assistant::Assistant()
    : config("data/config.txt"), logger("data/logs.txt"), reminders("data/reminders.txt"), ai("data/ai_intents.csv") {
    config.load();
    reminders.load();
    if (ai.load()) {
        logger.log("AI", "Loaded " + std::to_string(ai.exampleCount()) + " AI intent examples");
    } else {
        logger.log("WARN", "AI intent dataset was not loaded");
    }
}

void Assistant::greet() {
    std::cout
        << "\n============================================================\n"
        << " JarvisCppPro AI - desktop launcher, memory search, notes\n"
        << "============================================================\n";
    speak("I am online. Try: ai open vs code, search interview, or apps chrome.");
}

void Assistant::speak(const std::string& text) const {
    std::cout << "Jarvis > " << text << '\n';

#ifdef _WIN32
    std::string enableTts = Utils::toLower(config.get("enable_tts", "false"));
    if (enableTts == "true") {
        std::string safe = text;
        for (char& c : safe) {
            if (c == '\"') c = '\'';
        }
        std::string command = "powershell -Command \"Add-Type -AssemblyName System.Speech; "
                              "$speak = New-Object System.Speech.Synthesis.SpeechSynthesizer; "
                              "$speak.Speak('" + safe + "')\"";
        std::system(command.c_str());
    }
#endif
}

void Assistant::showHelp() const {
    std::cout
        << "\nJarvis command menu\n"
        << "------------------------------------------------------------\n"
        << "Core\n"
        << "  help                         Show this menu\n"
        << "  time                         Show current time\n"
        << "  date                         Show today's date\n"
        << "  system info                  Show CPU/RAM info\n"
        << "  battery                      Show battery status\n"
        << "\nAI desktop\n"
        << "  ai open vs code              Fuzzy-open an installed app\n"
        << "  apps chrome                  Return matching app candidates\n"
        << "  search interview             Return ranked local results\n"
        << "  ai search assignment         Same search, natural wording\n"
        << "\nWeb\n"
        << "  google dbms normalization    Open Google search\n"
        << "  youtube c++ oops tutorial    Open YouTube search\n"
        << "  wiki artificial intelligence Open Wikipedia search\n"
        << "  open site github.com         Open a website\n"
        << "\nNotes and reminders\n"
        << "  take note                    Save a note\n"
        << "  show notes                   Print notes\n"
        << "  summarize notes              AI-style note summary\n"
        << "  ai tasks                     Extract tasks from notes\n"
        << "  remind me YYYY-MM-DD HH:MM | your message\n"
        << "  show reminders\n"
        << "\nUtilities\n"
        << "  calc 45/9\n"
        << "  ai help\n"
        << "  exit\n"
        << "------------------------------------------------------------\n\n";
}

void Assistant::showAIHelp() const {
    std::cout
        << "\nAI examples:\n"
        << "------------------------------------------------------------\n"
        << "  ai open vs code\n"
        << "  ai launch calculator\n"
        << "  ai open chrome\n"
        << "  apps visual studio\n"
        << "  search project review\n"
        << "  ai search my notes for interview\n"
        << "  ai open youtube and search c++ oops tutorial\n"
        << "  ai google dbms normalization\n"
        << "  ai remind me 2026-03-30 18:30 to revise cnn notes\n"
        << "  ai calculate 45/9\n"
        << "  summarize notes\n"
        << "  ai tasks\n"
        << "------------------------------------------------------------\n\n";
}

bool Assistant::openUrl(const std::string& url) const {
#ifdef _WIN32
    auto result = reinterpret_cast<intptr_t>(ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
    return result > 32;
#else
    std::string cmd = "xdg-open '" + url + "'";
    return std::system(cmd.c_str()) == 0;
#endif
}

bool Assistant::openApplication(const std::string& appKey) const {
    auto candidates = buildAppCandidates(config, appKey);
    for (const auto& candidate : candidates) {
        if (candidate.score < 45) break;
        std::cout << "Trying app match: " << candidate.name
                  << " (" << candidate.score << "%)\n";
        if (launchTarget(candidate.target)) {
            return true;
        }
    }

    return launchTarget(appKey);
}

void Assistant::searchGoogle(const std::string& query) const {
    openUrl("https://www.google.com/search?q=" + Utils::urlEncode(query));
    speak("Opened Google search results.");
}

void Assistant::searchYouTube(const std::string& query) const {
    openUrl("https://www.youtube.com/results?search_query=" + Utils::urlEncode(query));
    speak("Opened YouTube search results.");
}

void Assistant::searchWikipedia(const std::string& query) const {
    openUrl("https://en.wikipedia.org/wiki/Special:Search?search=" + Utils::urlEncode(query));
    speak("Opened Wikipedia search page.");
}

void Assistant::takeNote() const {
    std::cout << "Enter note text: ";
    std::string note;
    std::getline(std::cin, note);

    std::ofstream out("data/notes.txt", std::ios::app);
    out << '[' << Utils::currentDateTime() << "] " << note << '\n';
    speak("Note saved successfully.");
}

void Assistant::showNotes() const {
    std::ifstream in("data/notes.txt");
    if (!in) {
        speak("No notes file found yet.");
        return;
    }
    std::string line;
    std::cout << "\nYour notes:\n";
    while (std::getline(in, line)) {
        std::cout << "- " << line << '\n';
    }
}

void Assistant::addReminder(const std::string& triggerAt, const std::string& message) {
    if (triggerAt.size() != 16 || message.empty()) {
        speak("Invalid reminder format. Use: remind me YYYY-MM-DD HH:MM | your message");
        return;
    }
    int id = reminders.addReminder(triggerAt, message);
    speak("Reminder added with id " + std::to_string(id) + ".");
}

void Assistant::showReminders() const {
    auto items = reminders.getAll();
    if (items.empty()) {
        speak("You have no reminders.");
        return;
    }
    std::cout << "\nReminders:\n";
    for (const auto& r : items) {
        std::cout << '[' << r.id << "] " << r.triggerAt << " | " << r.message
                  << " | status: " << (r.done ? "done" : "pending") << '\n';
    }
}

void Assistant::checkDueReminders() {
    auto due = reminders.getDueReminders();
    for (const auto& r : due) {
        speak("Reminder: " + r.message + " (scheduled for " + r.triggerAt + ")");
        reminders.markDone(r.id);
        logger.log("REMINDER", "Triggered reminder id=" + std::to_string(r.id));
    }
}

void Assistant::showSystemInfo() const {
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);

    std::cout << "\nSystem Information:\n";
    std::cout << "Processor architecture: " << si.wProcessorArchitecture << '\n';
    std::cout << "Number of processors: " << si.dwNumberOfProcessors << '\n';
    std::cout << "RAM total (MB): " << (mem.ullTotalPhys / (1024 * 1024)) << '\n';
    std::cout << "RAM available (MB): " << (mem.ullAvailPhys / (1024 * 1024)) << '\n';
#else
    speak("System info is only fully supported on Windows in this project.");
#endif
}

void Assistant::showBatteryStatus() const {
#ifdef _WIN32
    SYSTEM_POWER_STATUS status;
    if (GetSystemPowerStatus(&status)) {
        std::cout << "Battery percent: " << static_cast<int>(status.BatteryLifePercent) << "%\n";
        std::cout << "Charging: " << ((status.ACLineStatus == 1) ? "Yes" : "No") << '\n';
    } else {
        speak("Unable to fetch battery status.");
    }
#else
    speak("Battery status is only fully supported on Windows in this project.");
#endif
}

double Assistant::evaluateSimpleExpression(const std::string& expression, bool& ok) const {
    ok = false;
    std::string s = Utils::trim(expression);
    const char operators[] = {'+', '-', '*', '/'};
    for (char op : operators) {
        size_t pos = s.find(op);
        if (pos != std::string::npos && pos != 0 && pos + 1 < s.size()) {
            try {
                double left = std::stod(Utils::trim(s.substr(0, pos)));
                double right = std::stod(Utils::trim(s.substr(pos + 1)));
                ok = true;
                switch (op) {
                    case '+': return left + right;
                    case '-': return left - right;
                    case '*': return left * right;
                    case '/':
                        if (right == 0) { ok = false; return 0; }
                        return left / right;
                }
            } catch (...) {
                ok = false;
                return 0;
            }
        }
    }
    return 0;
}

void Assistant::calculate(const std::string& expression) const {
    bool ok = false;
    double result = evaluateSimpleExpression(expression, ok);
    if (!ok) {
        speak("Only simple expressions like 12+5, 20/4 or 7*8 are supported.");
        return;
    }
    std::cout << "Result: " << result << '\n';
}

bool Assistant::handleAIRequest(const std::string& request) {
    if (Utils::trim(request).empty()) {
        showAIHelp();
        return true;
    }

    AIIntentResult result = ai.understand(request);
    std::cout << "\nAI analysis:\n";
    std::cout << "  Intent: " << (result.label.empty() ? "UNKNOWN" : result.label) << '\n';
    std::cout << "  Confidence: " << std::fixed << std::setprecision(1) << (result.confidence * 100.0) << "%\n";
    std::cout << "  Reason: " << result.explanation << '\n';

    if (!result.executable) {
        speak("I understood part of that, but I need a clearer command or a missing detail.");
        logger.log("AI_LOW_CONFIDENCE", request);
        return true;
    }

    double threshold = 0.58;
    try {
        threshold = std::stod(config.get("ai_confidence_threshold", "0.58"));
    } catch (...) {
        threshold = 0.58;
    }

    std::cout << "  Translated command: " << result.suggestedCommand << '\n';

    if (result.confidence < threshold) {
        speak("I found a possible command, but confidence is low. Try a more specific request.");
        logger.log("AI_LOW_CONFIDENCE", request + " => " + result.suggestedCommand);
        return true;
    }

    logger.log("AI_ROUTE", request + " => " + result.suggestedCommand);
    return handle(result.suggestedCommand);
}

void Assistant::summarizeNotes() const {
    auto summary = ai.summarizeNotes("data/notes.txt", 3);
    if (summary.empty()) {
        speak("I could not find enough notes to summarize.");
        return;
    }

    std::cout << "\nAI note summary:\n";
    for (const auto& item : summary) {
        std::cout << "- " << item << '\n';
    }
}

void Assistant::showAITasks() const {
    auto tasks = ai.extractTasksFromNotes("data/notes.txt", 8);
    if (tasks.empty()) {
        speak("I did not find task-like notes yet.");
        return;
    }

    std::cout << "\nAI task insights from notes:\n";
    for (const auto& task : tasks) {
        std::cout << "- " << task << '\n';
    }
}

void Assistant::smartSearch(const std::string& query) const {
    std::string cleanQuery = Utils::trim(query);
    cleanQuery = std::regex_replace(cleanQuery, std::regex("\\b(my|the)?\\s*(notes|memory|local|jarvis)\\s+(for|about)\\b", std::regex_constants::icase), " ");
    cleanQuery = std::regex_replace(cleanQuery, std::regex("\\s+"), " ");
    cleanQuery = Utils::trim(cleanQuery);
    if (cleanQuery.empty()) {
        speak("Tell me what to search. Example: search interview notes");
        return;
    }

    std::vector<std::pair<std::string, std::string>> files = {
        {"Notes", "data/notes.txt"},
        {"Reminders", "data/reminders.txt"},
        {"README", "README.md"}
    };

    std::vector<SearchResult> results;
    for (const auto& file : files) {
        std::ifstream in(file.second);
        if (!in) continue;

        std::string line;
        int lineNumber = 0;
        while (std::getline(in, line)) {
            ++lineNumber;
            int score = scoreSearchLine(cleanQuery, line);
            if (score > 0) {
                results.push_back({
                    file.first + ":" + std::to_string(lineNumber),
                    shorten(line),
                    score
                });
            }
        }
    }

    std::sort(results.begin(), results.end(), [](const auto& a, const auto& b) {
        if (a.score == b.score) return a.source < b.source;
        return a.score > b.score;
    });

    std::cout << "\nAI search results for: " << cleanQuery << '\n'
              << "------------------------------------------------------------\n";

    if (results.empty()) {
        std::cout << "No local memory result found yet.\n";
    } else {
        std::size_t limit = std::min<std::size_t>(results.size(), 6);
        for (std::size_t i = 0; i < limit; ++i) {
            std::cout << i + 1 << ". " << results[i].source
                      << " | score " << results[i].score << '\n'
                      << "   " << results[i].text << '\n';
        }
    }

    std::cout << "\nWeb shortcuts you can open:\n"
              << "  Google:   https://www.google.com/search?q=" << Utils::urlEncode(cleanQuery) << '\n'
              << "  YouTube:  https://www.youtube.com/results?search_query=" << Utils::urlEncode(cleanQuery) << '\n'
              << "  Wiki:     https://en.wikipedia.org/wiki/Special:Search?search=" << Utils::urlEncode(cleanQuery) << '\n'
              << "------------------------------------------------------------\n";
}

void Assistant::showAppMatches(const std::string& query) const {
    auto candidates = buildAppCandidates(config, query);
    if (candidates.empty()) {
        speak("I could not find app candidates. Try apps chrome or ai open notepad.");
        return;
    }

    std::cout << "\nApp matches";
    if (!Utils::trim(query).empty()) {
        std::cout << " for: " << query;
    }
    std::cout << '\n'
              << "------------------------------------------------------------\n";

    std::size_t limit = std::min<std::size_t>(candidates.size(), 8);
    for (std::size_t i = 0; i < limit; ++i) {
        std::cout << i + 1 << ". " << candidates[i].name
                  << " | match " << candidates[i].score << "%\n"
                  << "   " << candidates[i].target << '\n';
    }
    std::cout << "------------------------------------------------------------\n";
}

bool Assistant::handle(const std::string& input) {
    ParsedCommand cmd = parser.parse(input);
    logger.log("INPUT", cmd.raw);

    switch (cmd.intent) {
        case Intent::HELP:
            showHelp();
            break;
        case Intent::EXIT_APP:
            speak("Goodbye. Have a productive day.");
            logger.log("EXIT", "Assistant closed by user");
            return false;
        case Intent::SHOW_TIME:
            speak("Current time is " + Utils::currentTime());
            break;
        case Intent::SHOW_DATE:
            speak("Today's date is " + Utils::currentDate());
            break;
        case Intent::OPEN_SITE: {
            std::string site = cmd.arg1;
            if (site.find("http") != 0) {
                if (site.find('.') == std::string::npos) {
                    site = "https://www." + site + ".com";
                } else {
                    site = "https://" + site;
                }
            }
            if (openUrl(site)) speak("Opening website.");
            else speak("Could not open website.");
            break;
        }
        case Intent::OPEN_APP:
            if (openApplication(cmd.arg1)) speak("Opening application.");
            else speak("Could not open that application. Check config.txt.");
            break;
        case Intent::GOOGLE_SEARCH:
            searchGoogle(cmd.arg1);
            break;
        case Intent::YOUTUBE_SEARCH:
            searchYouTube(cmd.arg1);
            break;
        case Intent::WIKIPEDIA_SEARCH:
            searchWikipedia(cmd.arg1);
            break;
        case Intent::TAKE_NOTE:
            takeNote();
            break;
        case Intent::SHOW_NOTES:
            showNotes();
            break;
        case Intent::ADD_REMINDER:
            addReminder(cmd.arg1, cmd.arg2);
            break;
        case Intent::SHOW_REMINDERS:
            showReminders();
            break;
        case Intent::SYSTEM_INFO:
            showSystemInfo();
            break;
        case Intent::BATTERY_STATUS:
            showBatteryStatus();
            break;
        case Intent::CALCULATE:
            calculate(cmd.arg1);
            break;
        case Intent::AI_HELP:
            showAIHelp();
            break;
        case Intent::AI_ASSIST:
            if (!handleAIRequest(cmd.arg1)) return false;
            break;
        case Intent::AI_TASKS:
            showAITasks();
            break;
        case Intent::SUMMARIZE_NOTES:
            summarizeNotes();
            break;
        case Intent::SMART_SEARCH:
            smartSearch(cmd.arg1);
            break;
        case Intent::APP_SEARCH:
            showAppMatches(cmd.arg1);
            break;
        default:
            speak("Sorry, I did not understand that command. Type help.");
            logger.log("WARN", "Unknown command: " + cmd.raw);
            break;
    }

    return true;
}
