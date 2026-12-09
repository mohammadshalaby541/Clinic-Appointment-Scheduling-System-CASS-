#include "Utils.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <cerrno>
#include <fstream>
#ifdef _WIN32
#include <direct.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#endif
using namespace std;


namespace Utils {

// strings

string trim(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

string toLower(const string& s) {
    string r = s;
    transform(r.begin(), r.end(), r.begin(),
                   [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return r;
}

bool containsIgnoreCase(const string& text, const string& part) {
    return toLower(text).find(toLower(part)) != string::npos;
}

bool toInt(const string& s, int& out) {
    if (s.empty() || s.size() > 9) return false;
    size_t start = (s[0] == '-') ? 1 : 0;
    if (start == s.size()) return false;
    for (size_t i = start; i < s.size(); ++i)
        if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
    out = stoi(s);
    return true;
}

bool isAllDigits(const string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}

string pad(const string& s, size_t width) {
    if (s.size() > width) return s.substr(0, width - 1) + ".";
    return s + string(width - s.size(), ' ');
}

vector<string> split(const string& s, char delim) {
    vector<string> out;
    string cur;
    for (char c : s) {
        if (c == delim) { out.push_back(cur); cur.clear(); }
        else cur += c;  // runs this alternative when the previuos condition is false.
    }
    out.push_back(cur);
    return out;
}

string join(const vector<string>& v, char delim) {
    string r;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) r += delim;
        r += v[i];
    }
    return r;
}

//  CSV

string joinCSV(const vector<string>& fields) {
    string line;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i) line += ',';
        const string& f = fields[i];
        if (f.find_first_of(",\"\n\r") == string::npos) {
            line += f;
        } else {
            line += '"';
            for (char c : f) {
                if (c == '"') line += "\"\"";
                else line += c;
            }
            line += '"';
        }
    }
    return line;
}

// Commas inside quoted fields stay part of the field rather than splitting a column.
vector<string> splitCSV(const string& line) {
    vector<string> out;
    string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
                else inQuotes = false;
            } else cur += c;
        } else {
            if (c == '"') inQuotes = true;
            else if (c == ',') { out.push_back(cur); cur.clear(); }
            else cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

// dates / times

static bool parseDate(const string& d, int& y, int& m, int& day) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (size_t i = 0; i < d.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!isdigit(static_cast<unsigned char>(d[i]))) return false;
    }
    y = stoi(d.substr(0, 4));
    m = stoi(d.substr(5, 2));
    day = stoi(d.substr(8, 2));
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || day < 1) return false;
    static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = dim[m - 1];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) maxDay = 29;
    return day <= maxDay;
}

static string formatDate(const tm& t) {
    char buf[48];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    return buf;
}

bool isValidDate(const string& date) {
    int y, m, d;
    return parseDate(date, y, m, d);
}

bool isValidTime(const string& time) {
    if (time.size() != 5 || time[2] != ':') return false;
    for (size_t i : {0u, 1u, 3u, 4u})
        if (!isdigit(static_cast<unsigned char>(time[i]))) return false;
    int h = stoi(time.substr(0, 2));
    int m = stoi(time.substr(3, 2));
    return h < 24 && m < 60;
}

int timeToMinutes(const string& time) {
    return stoi(time.substr(0, 2)) * 60 + stoi(time.substr(3, 2));
}

string minutesToTime(int minutes) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d", minutes / 60, minutes % 60);
    return buf;
}

int dayOfWeek(const string& date) {
    int y, m, d;
    if (!parseDate(date, y, m, d)) return -1;
    tm t{};
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    mktime(&t);
    return t.tm_wday;
}

string dayName(int dow) {
    static const char* names[] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                                  "Thursday", "Friday", "Saturday"};
    return (dow >= 0 && dow < 7) ? names[dow] : "?";
}

string shortDayName(int dow) {
    static const char* names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    return (dow >= 0 && dow < 7) ? names[dow] : "?";
}

string todayDate() {
    time_t now = time(nullptr);
    tm lt{};
#ifdef _WIN32
    if (localtime_s(&lt, &now) != 0) return {};
#else
    if (localtime_r(&now, &lt) == nullptr) return {};
#endif
    return formatDate(lt);
}

string nowTime() {
    time_t now = time(nullptr);
    tm lt{};
#ifdef _WIN32
    if (localtime_s(&lt, &now) != 0) return {};
#else
    if (localtime_r(&now, &lt) == nullptr) return {};
#endif
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d", lt.tm_hour, lt.tm_min);
    return buf;
}

string addDays(const string& date, int days) {
    int y, m, d;
    if (!parseDate(date, y, m, d)) return date;
    tm t{};
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d + days;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    mktime(&t);  // normalises the date
    return formatDate(t);
}

bool isInPast(const string& date, const string& time) {
    // ISO formats compare correctly as plain strings.
    string today = todayDate();
    if (date < today) return true;
    if (date == today && time < nowTime()) return true;
    return false;
}

// ======================= security =======================

string hashPassword(const string& password, const string& salt) {
    const uint64_t FNV_OFFSET = 1469598103934665603ULL;
    const uint64_t FNV_PRIME = 1099511628211ULL;
    uint64_t h = FNV_OFFSET;
    string data = salt + ":" + password;
    for (int round = 0; round < 2000; ++round) {
        for (unsigned char c : data) {
            h ^= c;
            h *= FNV_PRIME;
        }
        data = to_string(h) + salt;
    }
    char buf[20];
    snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(h));
    return buf;
}

// ======================= files =======================

bool loadLines(const string& path, vector<string>& lines) {
    ifstream in(path);
    if (!in) return false;
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!trim(line).empty()) lines.push_back(line);
    }
    return true;
}

bool ensureDirectory(const string& path) {
#ifdef _WIN32
    int result = _mkdir(path.c_str());
    if (result == 0) return true;
    if (errno != EEXIST) return false;

    DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
    int result = mkdir(path.c_str(), 0755);
    if (result == 0) return true;
    if (errno != EEXIST) return false;

    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
#endif
}

// Writes a complete temporary snapshot before updating the saved CSV file.
bool saveLines(const string& path, const vector<string>& lines) {
    string tmp = path + ".tmp";
    {
        ofstream out(tmp, ios::trunc);
        if (!out) return false;
        for (const auto& line : lines) out << line << '\n';
        out.flush();
        if (!out) return false;
    }

    // Keep a backup so replacing an existing file can be rolled back if rename fails.
    string backup = path + ".bak";
    remove(backup.c_str());
    if (rename(tmp.c_str(), path.c_str()) == 0) return true;
    if (rename(path.c_str(), backup.c_str()) != 0) {
        remove(tmp.c_str());
        return false;
    }
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        rename(backup.c_str(), path.c_str());
        remove(tmp.c_str());
        return false;
    }
    remove(backup.c_str());
    return true;
}

} // namespace Utils







