#include "Doctor.h"
#include "Utils.h"

#include <algorithm>
using namespace std;

Doctor::Doctor()
    : id_(0), startTime_("09:00"), endTime_("17:00"), slotMinutes_(30) {
    workDays_ = {false, true, true, true, true, true, false};  // Mon-Fri by default
}

Doctor::Doctor(int id, const string& name, const string& specialty)
    : Doctor() {
    id_ = id;
    name_ = name;
    specialty_ = specialty;
}

void Doctor::setSchedule(const array<bool, 7>& days, const string& start,
                         const string& end, int slotMinutes) {
    workDays_ = days;
    startTime_ = start;
    endTime_ = end;
    slotMinutes_ = slotMinutes;
}

bool Doctor::addOffDate(const string& date) {
    if (find(offDates_.begin(), offDates_.end(), date) != offDates_.end()) return false;
    offDates_.push_back(date);
    sort(offDates_.begin(), offDates_.end());
    return true;
}

bool Doctor::removeOffDate(const string& date) {
    auto it = find(offDates_.begin(), offDates_.end(), date);
    if (it == offDates_.end()) return false;
    offDates_.erase(it);
    return true;
}

bool Doctor::worksOnWeekday(int dow) const {
    return dow >= 0 && dow < 7 && workDays_[dow];
}

bool Doctor::isOffDate(const string& date) const {
    return find(offDates_.begin(), offDates_.end(), date) != offDates_.end();
}

bool Doctor::isWorkingDate(const string& date) const {
    if (!Utils::isValidDate(date)) return false;
    return worksOnWeekday(Utils::dayOfWeek(date)) && !isOffDate(date);
}

vector<string> Doctor::generateSlots(const string& date) const {
    vector<string> slots;
    if (!isWorkingDate(date)) return slots;
    int start = Utils::timeToMinutes(startTime_);
    int end = Utils::timeToMinutes(endTime_);
    for (int t = start; t + slotMinutes_ <= end; t += slotMinutes_)
        slots.push_back(Utils::minutesToTime(t));
    return slots;
}

string Doctor::workDaysString() const {
    vector<string> names;
    for (int d = 0; d < 7; ++d)
        if (workDays_[d]) names.push_back(Utils::shortDayName(d));
    return names.empty() ? "-" : Utils::join(names, ',');
}

string Doctor::csvHeader() {
    return "id,name,specialty,workDays,startTime,endTime,slotMinutes,offDates";
}

string Doctor::toCSV() const {
    string mask;
    for (bool b : workDays_) mask += b ? '1' : '0';
    return Utils::joinCSV({to_string(id_), name_, specialty_, mask, startTime_, endTime_,
                           to_string(slotMinutes_), Utils::join(offDates_, ';')});
}

bool Doctor::fromCSV(const string& line, Doctor& out) {
    auto f = Utils::splitCSV(line);
    if (f.size() != 8) return false;
    int id, slot;
    if (!Utils::toInt(f[0], id) || id <= 0) return false;
    if (f[3].size() != 7) return false;
    array<bool, 7> days{};
    for (int i = 0; i < 7; ++i) {
        if (f[3][i] != '0' && f[3][i] != '1') return false;
        days[i] = (f[3][i] == '1');
    }
    if (none_of(days.begin(), days.end(), [](bool working) { return working; })) return false;
    if (!Utils::isValidTime(f[4]) || !Utils::isValidTime(f[5])) return false;
    int startMinutes = Utils::timeToMinutes(f[4]);
    int endMinutes = Utils::timeToMinutes(f[5]);
    if (startMinutes >= endMinutes) return false;
    if (!Utils::toInt(f[6], slot) || slot < 5 || slot > 120) return false;
    if (endMinutes - startMinutes < slot) return false;

    Doctor d(id, f[1], f[2]);
    d.setSchedule(days, f[4], f[5], slot);
    if (!f[7].empty())
        for (const auto& od : Utils::split(f[7], ';'))
            if (Utils::isValidDate(od)) d.addOffDate(od);
    out = d;
    return true;
}



