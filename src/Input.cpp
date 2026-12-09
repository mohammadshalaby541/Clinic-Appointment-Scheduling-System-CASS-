#include "Input.h"
#include "Utils.h"

#include <iostream>
using namespace std;

namespace Input {

string readLine(const string& prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) throw InputClosed();
    return Utils::trim(line);
}

string readNonEmpty(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        if (!s.empty()) return s;
        cout << "  ! This field cannot be empty.\n";
    }
}

int readInt(const string& prompt, int minValue, int maxValue) {
    while (true) {
        string s = readLine(prompt);
        int v;
        if (Utils::toInt(s, v) && v >= minValue && v <= maxValue) return v;
        cout << "  ! Please enter a number between " << minValue << " and " << maxValue << ".\n";
    }
}

string readDate(const string& prompt, const string& defaultValue) {
    while (true) {
        string s = readLine(prompt);
        if (s.empty() && !defaultValue.empty()) return defaultValue;
        if (Utils::isValidDate(s)) return s;
        cout << "  ! Invalid date. Use the format YYYY-MM-DD (e.g. 2026-12-01).\n";
    }
}

string readTime(const string& prompt, const string& defaultValue) {
    while (true) {
        string s = readLine(prompt);
        if (s.empty() && !defaultValue.empty()) return defaultValue;
        if (Utils::isValidTime(s)) return s;
        cout << "  ! Invalid time. Use 24-hour HH:MM (e.g. 09:30).\n";
    }
}

bool confirm(const string& prompt) {
    while (true) {
        string s = Utils::toLower(readLine(prompt + " (y/n): "));
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        cout << "  ! Please answer y or n.\n";
    }
}

void pause() {
    readLine("\nPress Enter to continue...");
}

} // namespace Input

