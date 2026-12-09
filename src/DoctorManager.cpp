#include "DoctorManager.h"
#include "Utils.h"

#include <algorithm>
using namespace std;

DoctorManager::DoctorManager(const string& file) : file_(file), nextId_(1) {}

int DoctorManager::load() {
    doctors_.clear();
    nextId_ = 1;
    vector<string> lines;
    if (!Utils::loadLines(file_, lines)) return 0;  // first run: no file yet
    int skipped = 0;
    for (size_t i = 1; i < lines.size(); ++i) {     // line 0 is the header
        Doctor d;
        if (Doctor::fromCSV(lines[i], d)) {
            doctors_.push_back(d);
            nextId_ = max(nextId_, d.id() + 1);
        } else ++skipped;
    }
    return skipped;
}

bool DoctorManager::save() const {
    vector<string> lines{Doctor::csvHeader()};
    for (const auto& d : doctors_) lines.push_back(d.toCSV());
    return Utils::saveLines(file_, lines);
}

Doctor* DoctorManager::findMutable(int id) {
    for (auto& d : doctors_) if (d.id() == id) return &d;
    return nullptr;
}

const Doctor* DoctorManager::findById(int id) const {
    for (const auto& d : doctors_) if (d.id() == id) return &d;
    return nullptr;
}

int DoctorManager::addDoctor(const string& name, const string& specialty, string& err) {
    if (Utils::trim(name).empty()) { err = "Doctor name cannot be empty."; return 0; }
    if (Utils::trim(specialty).empty()) { err = "Specialty cannot be empty."; return 0; }
    doctors_.emplace_back(nextId_, Utils::trim(name), Utils::trim(specialty));
    if (!save()) {
        doctors_.pop_back();
        err = "Could not save data to disk.";
        return 0;
    }
    return nextId_++;
}

bool DoctorManager::editDoctor(int id, const string& name, const string& specialty, string& err) {
    Doctor* d = findMutable(id);
    if (!d) { err = "Doctor not found."; return false; }
    if (Utils::trim(name).empty() || Utils::trim(specialty).empty()) {
        err = "Name and specialty cannot be empty.";
        return false;
    }
    Doctor backup = *d;
    d->setName(Utils::trim(name));
    d->setSpecialty(Utils::trim(specialty));
    if (!save()) { *d = backup; err = "Could not save data to disk."; return false; }
    return true;
}

bool DoctorManager::setSchedule(int id, const array<bool, 7>& days, const string& start,
                                const string& end, int slotMinutes, string& err) {
    Doctor* d = findMutable(id);
    if (!d) { err = "Doctor not found."; return false; }
    if (none_of(days.begin(), days.end(), [](bool b) { return b; })) {
        err = "Select at least one working day.";
        return false;
    }
    if (!Utils::isValidTime(start) || !Utils::isValidTime(end)) { err = "Invalid time format (use HH:MM)."; return false; }
    int s = Utils::timeToMinutes(start), e = Utils::timeToMinutes(end);
    if (s >= e) { err = "Start time must be before end time."; return false; }
    if (slotMinutes < 5 || slotMinutes > 120) { err = "Slot length must be between 5 and 120 minutes."; return false; }
    if (e - s < slotMinutes) { err = "Working hours are shorter than one slot."; return false; }

    Doctor backup = *d;
    d->setSchedule(days, start, end, slotMinutes);
    if (!save()) { *d = backup; err = "Could not save data to disk."; return false; }
    return true;
}

bool DoctorManager::addOffDate(int id, const string& date, string& err) {
    Doctor* d = findMutable(id);
    if (!d) { err = "Doctor not found."; return false; }
    if (!Utils::isValidDate(date)) { err = "Invalid date."; return false; }
    if (date < Utils::todayDate()) { err = "Off days cannot be in the past."; return false; }
    Doctor backup = *d;
    if (!d->addOffDate(date)) { err = "That date is already an off day."; return false; }
    if (!save()) { *d = backup; err = "Could not save data to disk."; return false; }
    return true;
}

bool DoctorManager::removeOffDate(int id, const string& date, string& err) {
    Doctor* d = findMutable(id);
    if (!d) { err = "Doctor not found."; return false; }
    Doctor backup = *d;
    if (!d->removeOffDate(date)) { err = "That date is not an off day for this doctor."; return false; }
    if (!save()) { *d = backup; err = "Could not save data to disk."; return false; }
    return true;
}

