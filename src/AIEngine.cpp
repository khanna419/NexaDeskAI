#include "AIEngine.h"
#include "Utils.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <limits>
#include <regex>
#include <set>
#include <sstream>

AIEngine::AIEngine(const std::string& datasetPath) : datasetPath(datasetPath) {}

bool AIEngine::load() {
    examples.clear();
    commandTemplates.clear();

    std::ifstream in(datasetPath);
    if (!in) return false;

    std::string line;
    while (std::getline(in, line)) {
        line = Utils::trim(line);
        if (line.empty() || line[0] == '#') continue;

        auto parts = Utils::split(line, '|');
        if (parts.size() < 3) continue;

        TrainingExample example;
        example.label = Utils::trim(parts[0]);
        example.commandTemplate = Utils::trim(parts[1]);
        example.phrase = Utils::trim(parts[2]);

        if (!example.label.empty() && !example.phrase.empty()) {
            examples.push_back(example);
            if (commandTemplates.find(example.label) == commandTemplates.end()) {
                commandTemplates[example.label] = example.commandTemplate;
            }
        }
    }

    train();
    return !examples.empty();
}

std::size_t AIEngine::exampleCount() const {
    return examples.size();
}

void AIEngine::train() {
    labelExampleCounts.clear();
    labelTokenCounts.clear();
    tokenCountsByLabel.clear();
    vocabulary.clear();

    std::set<std::string> vocab;
    for (const auto& example : examples) {
        ++labelExampleCounts[example.label];
        tokenCountsByLabel[example.label];
        labelTokenCounts[example.label];

        for (const auto& token : tokenize(example.phrase)) {
            if (isStopWord(token)) continue;
            ++tokenCountsByLabel[example.label][token];
            ++labelTokenCounts[example.label];
            vocab.insert(token);
        }
    }

    vocabulary.assign(vocab.begin(), vocab.end());
}

std::vector<std::string> AIEngine::tokenize(const std::string& text) const {
    std::vector<std::string> tokens;
    std::string current;

    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            current.push_back(static_cast<char>(std::tolower(c)));
        } else if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

bool AIEngine::isStopWord(const std::string& token) const {
    static const std::set<std::string> stopWords = {
        "a", "an", "and", "are", "can", "could", "for", "i", "is", "it",
        "me", "my", "of", "on", "please", "the", "to", "you"
    };
    return stopWords.find(token) != stopWords.end();
}

double AIEngine::scoreLabel(const std::string& label, const std::vector<std::string>& tokens) const {
    const double labelCount = static_cast<double>(labelExampleCounts.at(label));
    const double totalExamples = static_cast<double>(examples.size());
    const double vocabSize = static_cast<double>(std::max<std::size_t>(vocabulary.size(), 1));

    double score = std::log(labelCount / totalExamples);
    auto labelTokensIt = tokenCountsByLabel.find(label);
    static const std::unordered_map<std::string, int> emptyTokens;
    const auto& labelTokens = labelTokensIt == tokenCountsByLabel.end() ? emptyTokens : labelTokensIt->second;
    const double totalTokens = static_cast<double>(labelTokenCounts.at(label));

    for (const auto& token : tokens) {
        if (isStopWord(token)) continue;
        auto tokenIt = labelTokens.find(token);
        const double count = tokenIt == labelTokens.end() ? 0.0 : static_cast<double>(tokenIt->second);
        score += std::log((count + 1.0) / (totalTokens + vocabSize));
    }

    return score;
}

AIIntentResult AIEngine::understand(const std::string& input) const {
    AIIntentResult result;
    auto tokens = tokenize(input);

    if (examples.empty() || tokens.empty()) {
        result.explanation = "No AI training examples were loaded.";
        return result;
    }

    std::string lowered = Utils::toLower(input);
    auto has = [&](const std::string& text) {
        return lowered.find(text) != std::string::npos;
    };
    auto hasWord = [&](const std::string& word) {
        return std::regex_search(lowered, std::regex("\\b" + word + "\\b"));
    };
    auto quickResult = [&](const std::string& label, double confidence, const std::string& reason) {
        AIIntentResult routed;
        routed.label = label;
        routed.suggestedCommand = buildCommand(label, input);
        routed.executable = !routed.suggestedCommand.empty();
        routed.confidence = confidence;
        routed.explanation = reason;
        return routed;
    };

    if (has("help") || has("commands") || has("features") || has("can you do")) {
        return quickResult("HELP", 0.96, "Matched direct help keywords");
    }
    if (has("exit") || has("quit") || has("close program") || has("goodbye")) {
        return quickResult("EXIT_APP", 0.92, "Matched exit keywords");
    }
    if (!extractCalculation(input).empty() && (has("calculate") || has("solve") || has("compute") || has("what is"))) {
        return quickResult("CALCULATE", 0.92, "Matched arithmetic expression");
    }
    if (hasWord("reminders") && (has("show") || has("display") || has("list") || has("pending") || has("what") || has("have"))) {
        return quickResult("SHOW_REMINDERS", 0.93, "Matched reminder list keywords");
    }
    if (hasWord("reminder") && (has("show") || has("display") || has("list") || has("pending"))) {
        return quickResult("SHOW_REMINDERS", 0.93, "Matched reminder list keywords");
    }
    if (hasWord("notes") && (has("show") || has("display") || has("read") || has("list") || has("saved"))) {
        return quickResult("SHOW_NOTES", 0.93, "Matched saved notes keywords");
    }
    if ((hasWord("search") || hasWord("find") || has("look up")) &&
        (hasWord("notes") || hasWord("memory") || hasWord("local") || hasWord("jarvis"))) {
        return quickResult("SMART_SEARCH", 0.94, "Matched local memory search keywords");
    }
    if ((hasWord("apps") || hasWord("app") || hasWord("applications") || hasWord("programs")) &&
        (hasWord("find") || hasWord("search") || hasWord("list") || hasWord("show"))) {
        return quickResult("APP_SEARCH", 0.93, "Matched app search keywords");
    }
    if (has("remind me") || has("set a reminder") || has("notify") || has("schedule reminder")) {
        return quickResult("ADD_REMINDER", 0.95, "Matched reminder scheduling keywords");
    }
    if ((has(".com") || has(".org") || has(".in") || has("website") || has("site") || has("visit") || has("go to")) &&
        (hasWord("open") || hasWord("launch") || hasWord("visit") || has("go to"))) {
        return quickResult("OPEN_SITE", 0.90, "Matched website launch keywords");
    }
    if (has("youtube") || hasWord("watch") || hasWord("video") || hasWord("play")) {
        return quickResult("YOUTUBE_SEARCH", 0.94, "Matched video search keywords");
    }
    if (has("wikipedia") || hasWord("wiki") || hasWord("article")) {
        return quickResult("WIKIPEDIA_SEARCH", 0.94, "Matched encyclopedia search keywords");
    }
    if (has("battery") || has("charging") || has("power status")) {
        return quickResult("BATTERY_STATUS", 0.94, "Matched battery and power keywords");
    }
    if (hasWord("system") || hasWord("processor") || hasWord("ram") || has("computer specification")) {
        return quickResult("SYSTEM_INFO", 0.94, "Matched system information keywords");
    }
    if ((hasWord("note") || hasWord("notes")) && (hasWord("take") || hasWord("save") || hasWord("write") || hasWord("capture"))) {
        return quickResult("TAKE_NOTE", 0.93, "Matched note capture keywords");
    }
    if (has("write this down")) {
        return quickResult("TAKE_NOTE", 0.93, "Matched note capture keywords");
    }
    if (hasWord("time") || hasWord("clock")) {
        return quickResult("SHOW_TIME", 0.92, "Matched time keywords");
    }
    if (hasWord("date") || has("today")) {
        return quickResult("SHOW_DATE", 0.92, "Matched date keywords");
    }
    if (hasWord("open") || hasWord("launch") || hasWord("start") || hasWord("run")) {
        return quickResult("OPEN_APP", 0.89, "Matched application launch keywords");
    }
    if (has("google") || hasWord("search") || hasWord("find") || has("look up")) {
        return quickResult("GOOGLE_SEARCH", 0.88, "Matched web search keywords");
    }

    std::string bestLabel;
    std::string secondLabel;
    double bestScore = -std::numeric_limits<double>::infinity();
    double secondScore = -std::numeric_limits<double>::infinity();

    for (const auto& entry : labelExampleCounts) {
        double score = scoreLabel(entry.first, tokens);
        if (score > bestScore) {
            secondScore = bestScore;
            secondLabel = bestLabel;
            bestScore = score;
            bestLabel = entry.first;
        } else if (score > secondScore) {
            secondScore = score;
            secondLabel = entry.first;
        }
    }

    result.label = bestLabel;
    result.suggestedCommand = buildCommand(bestLabel, input);
    result.executable = !result.suggestedCommand.empty();

    const double gap = std::isfinite(secondScore) ? bestScore - secondScore : 4.0;
    result.confidence = 1.0 / (1.0 + std::exp(-gap));

    std::ostringstream explanation;
    explanation << "Matched " << bestLabel << " from " << labelExampleCounts.at(bestLabel)
                << " examples";
    if (!secondLabel.empty()) {
        explanation << "; next closest was " << secondLabel;
    }
    result.explanation = explanation.str();

    return result;
}

std::string AIEngine::extractQuery(const std::string& input, const std::vector<std::string>& phrasesToRemove) const {
    std::string query = Utils::toLower(Utils::trim(input));

    for (const auto& phrase : phrasesToRemove) {
        std::string loweredPhrase = Utils::toLower(phrase);
        std::string pattern;
        for (unsigned char c : loweredPhrase) {
            if (std::isspace(c)) {
                pattern += "\\s+";
            } else if (std::isalnum(c)) {
                pattern.push_back(static_cast<char>(c));
            }
        }
        if (!pattern.empty()) {
            query = std::regex_replace(query, std::regex("\\b" + pattern + "\\b"), " ");
        }
    }

    query = std::regex_replace(query, std::regex("\\s+"), " ");
    return Utils::trim(query);
}

std::string AIEngine::extractCalculation(const std::string& input) const {
    std::smatch match;
    std::regex expression("(-?\\d+(?:\\.\\d+)?\\s*[+\\-*/]\\s*-?\\d+(?:\\.\\d+)?)");
    if (std::regex_search(input, match, expression)) {
        return Utils::trim(match.str(1));
    }
    return "";
}

std::string AIEngine::buildReminderCommand(const std::string& input) const {
    std::smatch match;
    std::regex dateTime("(\\d{4}-\\d{2}-\\d{2}\\s+\\d{2}:\\d{2})");
    if (!std::regex_search(input, match, dateTime)) {
        return "";
    }

    std::string trigger = match.str(1);
    std::string message = input.substr(static_cast<std::size_t>(match.position()) + trigger.size());
    message = std::regex_replace(message, std::regex("^[\\s|:,-]*(to|about)?\\s*"), "");
    message = Utils::trim(message);

    if (message.empty()) {
        message = "follow up";
    }

    return "remind me " + trigger + " | " + message;
}

std::string AIEngine::buildCommand(const std::string& label, const std::string& input) const {
    if (label == "HELP") return "help";
    if (label == "SHOW_TIME") return "time";
    if (label == "SHOW_DATE") return "date";
    if (label == "TAKE_NOTE") return "take note";
    if (label == "SHOW_NOTES") return "show notes";
    if (label == "SHOW_REMINDERS") return "show reminders";
    if (label == "SYSTEM_INFO") return "system info";
    if (label == "BATTERY_STATUS") return "battery";
    if (label == "EXIT_APP") return "exit";

    if (label == "GOOGLE_SEARCH") {
        std::string query = extractQuery(input, {"google", "search", "find", "look up", "for", "about", "please", "on"});
        return query.empty() ? "" : "google " + query;
    }

    if (label == "SMART_SEARCH") {
        std::string query = extractQuery(input, {"search", "find", "look up", "my", "notes", "memory", "local", "jarvis", "for", "about"});
        return query.empty() ? "" : "search " + query;
    }

    if (label == "APP_SEARCH") {
        std::string query = extractQuery(input, {"search", "find", "list", "show", "apps", "app", "applications", "programs", "for", "about"});
        return query.empty() ? "apps" : "apps " + query;
    }

    if (label == "YOUTUBE_SEARCH") {
        std::string query = extractQuery(input, {"youtube", "video", "watch", "play", "search", "open", "and", "for", "about"});
        return query.empty() ? "" : "youtube " + query;
    }

    if (label == "WIKIPEDIA_SEARCH") {
        std::string query = extractQuery(input, {"wiki", "wikipedia", "article", "search", "for", "about"});
        return query.empty() ? "" : "wiki " + query;
    }

    if (label == "OPEN_SITE") {
        std::string site = extractQuery(input, {"open", "site", "website", "visit", "go to", "launch"});
        return site.empty() ? "" : "open site " + site;
    }

    if (label == "OPEN_APP") {
        std::string app = extractQuery(input, {"open", "app", "application", "launch", "start", "run"});
        return app.empty() ? "" : "open app " + app;
    }

    if (label == "CALCULATE") {
        std::string expression = extractCalculation(input);
        return expression.empty() ? "" : "calc " + expression;
    }

    if (label == "ADD_REMINDER") {
        return buildReminderCommand(input);
    }

    return "";
}

std::vector<std::string> AIEngine::summarizeNotes(const std::string& notesPath, std::size_t maxSentences) const {
    std::ifstream in(notesPath);
    if (!in) return {};

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        line = Utils::trim(line);
        if (!line.empty()) {
            lines.push_back(line);
        }
    }

    if (lines.size() <= maxSentences) {
        return lines;
    }

    std::unordered_map<std::string, int> documentFrequency;
    std::vector<std::vector<std::string>> tokenizedLines;
    for (const auto& item : lines) {
        std::set<std::string> uniqueTerms;
        std::vector<std::string> tokens;
        for (const auto& token : tokenize(item)) {
            if (!isStopWord(token) && token.size() > 2) {
                tokens.push_back(token);
                uniqueTerms.insert(token);
            }
        }
        for (const auto& token : uniqueTerms) {
            ++documentFrequency[token];
        }
        tokenizedLines.push_back(tokens);
    }

    std::vector<std::pair<std::size_t, double>> scored;
    for (std::size_t i = 0; i < tokenizedLines.size(); ++i) {
        std::unordered_map<std::string, int> termFrequency;
        for (const auto& token : tokenizedLines[i]) {
            ++termFrequency[token];
        }

        double score = 0.0;
        for (const auto& entry : termFrequency) {
            double idf = std::log((1.0 + static_cast<double>(lines.size())) /
                                  (1.0 + static_cast<double>(documentFrequency[entry.first]))) + 1.0;
            score += static_cast<double>(entry.second) * idf;
        }

        if (!tokenizedLines[i].empty()) {
            score /= std::sqrt(static_cast<double>(tokenizedLines[i].size()));
        }

        scored.push_back({i, score});
    }

    std::sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) {
        if (a.second == b.second) return a.first < b.first;
        return a.second > b.second;
    });

    scored.resize(std::min(maxSentences, scored.size()));
    std::sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });

    std::vector<std::string> summary;
    for (const auto& item : scored) {
        summary.push_back(lines[item.first]);
    }
    return summary;
}

std::vector<std::string> AIEngine::extractTasksFromNotes(const std::string& notesPath, std::size_t maxTasks) const {
    std::ifstream in(notesPath);
    if (!in) return {};

    static const std::vector<std::string> taskSignals = {
        "todo", "call", "complete", "deadline", "email", "finish", "follow up",
        "prepare", "review", "schedule", "send", "study", "submit", "update"
    };

    std::vector<std::string> tasks;
    std::string line;
    std::regex datePattern("(\\d{4}-\\d{2}-\\d{2}|\\btomorrow\\b|\\btoday\\b|\\btonight\\b|\\bmorning\\b|\\bevening\\b)");

    while (std::getline(in, line)) {
        std::string content = std::regex_replace(line, std::regex("^\\[[^\\]]+\\]\\s*"), "");
        std::string lowered = Utils::toLower(content);
        bool looksLikeTask = std::regex_search(lowered, datePattern);

        for (const auto& signal : taskSignals) {
            std::string pattern;
            for (unsigned char c : signal) {
                if (std::isspace(c)) {
                    pattern += "\\s+";
                } else if (std::isalnum(c)) {
                    pattern.push_back(static_cast<char>(c));
                }
            }
            if (!pattern.empty() && std::regex_search(lowered, std::regex("\\b" + pattern + "\\b"))) {
                looksLikeTask = true;
                break;
            }
        }

        if (looksLikeTask) {
            tasks.push_back(Utils::trim(line));
            if (tasks.size() >= maxTasks) break;
        }
    }

    return tasks;
}
