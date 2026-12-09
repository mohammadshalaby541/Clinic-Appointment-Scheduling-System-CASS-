#include "PatientManager.h"
#include "Utils.h"

#include <algorithm>
using namespace std;

PatientManager::PatientManager(const string& file) : file_(file), nextId_(1) {}

int PatientManager::load() {
    patients_.clear();
    nextId_ = 1;
    vector<string> lines;
    if (!Utils::loadLines(file_, lines)) return 0;
    int skipped = 0;
    for (size_t i = 1; i < lines.size(); ++i) {
        Patient p;
        if (Patient::fromCSV(lines[i], p)) {
            patients_.push_back(p);
            nextId_ = max(nextId_, p.id() + 1);
        } else ++skipped;
    }
    return skipped;
}

bool PatientManager::save() const {
    vector<string> lines{Patient::csvHeader()};
    for (const auto& p : patients_) lines.push_back(p.toCSV());
    return Utils::saveLines(file_, lines);
}

bool PatientManager::validate(const string& name, int age, const string& gender,
                              const string& phone, const string& address, string& err) {
    if (Utils::trim(name).empty()) { err = "Patient name cannot be empty."; return false; }
    if (age < 0 || age > 120) { err = "Age must be between 0 and 120."; return false; }
    if (gender != "Male" && gender != "Female" && gender != "Other") {
        err = "Gender must be Male, Female or Other.";
        return false;
    }
    string digits = phone;
    if (!digits.empty() && digits[0] == '+') digits.erase(0, 1);
    if (!Utils::isAllDigits(digits) || digits.size() < 7 || digits.size() > 15) {
        err = "Phone must contain 7-15 digits (optional leading +).";
        return false;
    }
    if (Utils::trim(address).empty()) { err = "Address cannot be empty."; return false; }
    return true;
}

int PatientManager::addPatient(const string& name, int age, const string& gender,
                               const string& phone, const string& address, string& err) {
    if (!validate(name, age, gender, phone, address, err)) return 0;
    patients_.emplace_back(nextId_, Utils::trim(name), age, gender, Utils::trim(phone), Utils::trim(address));
    if (!save()) {
        patients_.pop_back();
        err = "Could not save data to disk.";
        return 0;
    }
    return nextId_++;
}

Patient* PatientManager::findMutable(int id) {
    for (auto& p : patients_) if (p.id() == id) return &p;
    return nullptr;
}

const Patient* PatientManager::findById(int id) const {
    for (const auto& p : patients_) if (p.id() == id) return &p;
    return nullptr;
}

bool PatientManager::updatePatient(int id, const string& name, int age, const string& gender,
                                   const string& phone, const string& address, string& err) {
    Patient* p = findMutable(id);
    if (!p) { err = "Patient not found."; return false; }
    if (!validate(name, age, gender, phone, address, err)) return false;
    Patient backup = *p;
    p->setName(Utils::trim(name));
    p->setAge(age);
    p->setGender(gender);
    p->setPhone(Utils::trim(phone));
    p->setAddress(Utils::trim(address));
    if (!save()) { *p = backup; err = "Could not save data to disk."; return false; }
    return true;
}

vector<Patient> PatientManager::search(const string& rawQuery) const {
    string q = Utils::trim(rawQuery);
    vector<Patient> result;
    if (q.empty()) return result;

    int idQuery = 0;
    bool numeric = Utils::isAllDigits(q);
    bool treatAsId = numeric && q.size() <= 9 && Utils::toInt(q, idQuery);

    for (const auto& p : patients_) {
        bool match = false;
        if (treatAsId && p.id() == idQuery) match = true;
        if (Utils::containsIgnoreCase(p.name(), q)) match = true;
        if (numeric || q[0] == '+') {
            if (p.phone().find(q) != string::npos) match = true;
        }
        if (match) result.push_back(p);
    }
    return result;
}


