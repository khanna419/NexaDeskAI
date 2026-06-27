# JarvisCppPro AI

An AI-enhanced C++ desktop assistant that combines command automation, file-based persistence, reminders, note management, and a lightweight local NLP intent engine.

This version was upgraded to better match Akshat Khanna's resume stack: C++, OOP, DSA-style scoring, Python, AI/ML, automation, file handling, QA/testing, and clean modular design.

## What Makes This Version Strong

- Built in modern C++ with a multi-file OOP architecture.
- Adds a standalone `AIEngine` module for natural language command routing.
- Uses a hybrid NLP router: direct intent signals first, then a Naive Bayes-style text classifier trained from `data/ai_intents.csv`.
- Converts natural language into executable assistant commands with confidence scoring.
- Adds fuzzy Windows app launching from config aliases, common app names, and Start Menu shortcuts.
- Adds terminal-returning AI search across notes, reminders, and README content.
- Adds AI note summarization using extractive NLP-style term scoring.
- Extracts task-like action items from saved notes.
- Includes a Python evaluation script to validate the intent dataset.
- Preserves the original assistant features: apps, websites, reminders, notes, calculator, logs, battery, and system information.

## New AI Commands

```text
ai open youtube and search c++ oops tutorial
ai open vs code
ai launch calculator
ai find apps chrome
apps visual studio
search interview
ai search my notes for assignment
ai launch notepad
ai google dbms normalization
ai remind me 2026-03-30 18:30 to revise cnn notes
ai calculate 45/9
summarize notes
ai tasks
ai help
```

## Existing Commands

```text
help
time
date
open site google.com
open app notepad
open app calculator
open app chrome
apps chrome
search project review
google dbms normalization
youtube c++ oops tutorial
wiki bharati vidyapeeth
take note
show notes
remind me 2026-03-30 18:30 | call mom
show reminders
system info
battery
calc 45/9
exit
```

## Folder Structure

```text
JarvisCppProAI/
|-- include/
|   |-- AIEngine.h
|   |-- Assistant.h
|   |-- CommandParser.h
|   |-- ConfigManager.h
|   |-- Logger.h
|   |-- ReminderManager.h
|   `-- Utils.h
|-- src/
|   |-- AIEngine.cpp
|   |-- Assistant.cpp
|   |-- CommandParser.cpp
|   |-- ConfigManager.cpp
|   |-- Logger.cpp
|   |-- ReminderManager.cpp
|   |-- Utils.cpp
|   `-- main.cpp
|-- data/
|   |-- ai_intents.csv
|   |-- config.txt
|   |-- notes.txt
|   |-- reminders.txt
|   `-- logs.txt
|-- scripts/
|   `-- evaluate_ai_intents.py
`-- CMakeLists.txt
```

## Build And Run

### With g++

From the project folder:

```bash
g++ -std=c++17 src/*.cpp -Iinclude -o jarvis.exe
./jarvis.exe
```

On your Windows/MSYS2 setup:

```powershell
& "C:\msys64\ucrt64\bin\g++.exe" -std=c++17 src\main.cpp src\AIEngine.cpp src\Assistant.cpp src\CommandParser.cpp src\ConfigManager.cpp src\Logger.cpp src\ReminderManager.cpp src\Utils.cpp -Iinclude -o jarvis.exe
.\jarvis.exe
```

### With CMake

```bash
mkdir build
cd build
cmake ..
cmake --build .
./JarvisCppPro
```

## Evaluate The AI Intent Dataset

```bash
python scripts/evaluate_ai_intents.py
```

The script performs leave-one-out validation on the examples in `data/ai_intents.csv` and reports classifier accuracy plus any misclassifications.

## Resume Title

**AI-Powered Desktop Assistant using C++, NLP, and Python**

## Resume Bullets

- Enhanced a modular C++ desktop assistant with a local NLP intent engine that maps natural language requests to executable automation commands using confidence scoring.
- Built a fuzzy AI app launcher that resolves user-friendly names such as `vs code`, `calculator`, or `chrome` through aliases, configuration, and Windows Start Menu shortcut discovery.
- Added terminal-returning smart search across notes, reminders, and README content, providing ranked results without forcing every query into a browser.
- Implemented AI-style note summarization and task extraction using tokenization, term weighting, and file-based persistence across notes, reminders, logs, and configuration data.
- Built a Python evaluation utility to validate intent classification quality, connecting the C++ application to an AI/ML workflow aligned with practical QA and testing.
- Improved maintainability through separation of concerns across assistant logic, command parsing, AI inference, reminders, logging, configuration, and utility modules.

## Technical Problem I Solved

The hardest technical problem was converting messy natural language into reliable desktop actions without making the assistant unsafe or unpredictable. A normal rule-based parser only works when the user types exact commands like `youtube c++ tutorial`, but real users say things like `ai open vs code`, `ai find apps chrome`, `search my notes for interview`, or `ai remind me 2026-03-30 18:30 to revise cnn notes`.

I solved this by adding a separate AI intent layer. The `AIEngine` uses direct NLP signals for obvious requests, falls back to a Naive Bayes-style scorer trained from `data/ai_intents.csv`, generates the closest command, and only executes it when confidence passes the threshold in `data/config.txt`. For apps, Jarvis now ranks candidates from config aliases, common Windows app names, and Start Menu shortcuts. For search, it returns ranked local results directly in the terminal and also prints web-search shortcut URLs.

## Why I Am Proud Of It

I am proud of this project because it connects systems programming with AI in a practical way. Instead of building a demo-only chatbot, I integrated AI into a working C++ automation tool with logging, reminders, notes, configuration, and testing support. It shows that I can take an existing codebase, identify a real limitation, design a modular solution, and improve the user experience without sacrificing reliability.
