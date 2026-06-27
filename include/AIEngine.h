#ifndef AIENGINE_H
#define AIENGINE_H

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

struct AIIntentResult {
    std::string label;
    std::string suggestedCommand;
    std::string explanation;
    double confidence = 0.0;
    bool executable = false;
};

class AIEngine {
public:
    explicit AIEngine(const std::string& datasetPath);

    bool load();
    std::size_t exampleCount() const;
    AIIntentResult understand(const std::string& input) const;
    std::vector<std::string> summarizeNotes(const std::string& notesPath, std::size_t maxSentences = 3) const;
    std::vector<std::string> extractTasksFromNotes(const std::string& notesPath, std::size_t maxTasks = 8) const;

private:
    struct TrainingExample {
        std::string label;
        std::string commandTemplate;
        std::string phrase;
    };

    std::string datasetPath;
    std::vector<TrainingExample> examples;
    std::unordered_map<std::string, std::string> commandTemplates;
    std::unordered_map<std::string, int> labelExampleCounts;
    std::unordered_map<std::string, int> labelTokenCounts;
    std::unordered_map<std::string, std::unordered_map<std::string, int>> tokenCountsByLabel;
    std::vector<std::string> vocabulary;

    void train();
    std::vector<std::string> tokenize(const std::string& text) const;
    bool isStopWord(const std::string& token) const;
    double scoreLabel(const std::string& label, const std::vector<std::string>& tokens) const;
    std::string buildCommand(const std::string& label, const std::string& input) const;
    std::string extractQuery(const std::string& input, const std::vector<std::string>& phrasesToRemove) const;
    std::string extractCalculation(const std::string& input) const;
    std::string buildReminderCommand(const std::string& input) const;
};

#endif
