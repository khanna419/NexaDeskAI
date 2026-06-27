#include "Assistant.h"
#include <iostream>
#include <string>

int main() {
    Assistant assistant;
    assistant.greet();

    while (true) {
        assistant.checkDueReminders();
        std::cout << "\nYou    > ";
        std::string input;
        std::getline(std::cin, input);

        if (input.empty()) {
            continue;
        }

        if (!assistant.handle(input)) {
            break;
        }
    }

    return 0;
}
