// Input.h - validated console input (re-prompts until the value is valid, so bad input never crashes the app)
#ifndef INPUT_H
#define INPUT_H

#include <stdexcept>
#include <string>
using namespace std;

// Thrown when stdin is closed (Ctrl+Z / Ctrl+D) so the program can exit cleanly.
struct InputClosed : public runtime_error {
    InputClosed() : runtime_error("input closed") {}
};

namespace Input {

string readLine(const string& prompt);                     // trimmed, may be empty
string readNonEmpty(const string& prompt);
int readInt(const string& prompt, int minValue, int maxValue);
string readDate(const string& prompt, const string& defaultValue = "");
string readTime(const string& prompt, const string& defaultValue = "");
bool confirm(const string& prompt);                              // y / n
void pause();

} // namespace Input

#endif

