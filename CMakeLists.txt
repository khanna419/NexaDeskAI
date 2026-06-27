cmake_minimum_required(VERSION 3.16)
project(JarvisCppPro)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(JarvisCppPro
    src/main.cpp
    src/AIEngine.cpp
    src/Assistant.cpp
    src/CommandParser.cpp
    src/ConfigManager.cpp
    src/Logger.cpp
    src/ReminderManager.cpp
    src/Utils.cpp
)
