// Utils.h  shared helpers: strings, CSV, dates/times, hashing, file I/O
#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
using namespace std;

namespace Utils {

// strings
string trim(const string& s);
string toLower(const string& s);
bool containsIgnoreCase(const string& text, const string& part);
bool toInt(const string& s, int& out);   // strict: whole string must be an int
bool isAllDigits(const string& s);
string pad(const string& s, size_t width);  // pad / truncate for table output
vector<string> split(const string& s, char delim);
string join(const vector<string>& v, char delim);

// CSV
string joinCSV(const vector<string>& fields);
vector<string> splitCSV(const string& line);

// dates (YYYY-MM-DD) and times (HH:MM, 24h)
bool isValidDate(const string& date);
bool isValidTime(const string& time);
int timeToMinutes(const string& time);
string minutesToTime(int minutes);
int dayOfWeek(const string& date);
string dayName(int dow);
string shortDayName(int dow);
string todayDate();
string nowTime();
string addDays(const string& date, int days);
bool isInPast(const string& date, const string& time);

//  security

string hashPassword(const string& password, const string& salt);

// file helpers
bool ensureDirectory(const string& path);
bool loadLines(const string& path, vector<string>& lines);       // false if file missing
bool saveLines(const string& path, const vector<string>& lines); // write temp file, then replace

}

#endif


