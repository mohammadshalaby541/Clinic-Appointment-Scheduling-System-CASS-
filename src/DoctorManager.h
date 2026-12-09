// DoctorManager.h - doctor profiles, weekly schedules and off days (FR-7, FR-8)
#ifndef DOCTORMANAGER_H
#define DOCTORMANAGER_H

#include "Doctor.h"

#include <array>
#include <string>
#include <vector>
using namespace std;

class DoctorManager {
public:
    explicit DoctorManager(const string& file);

    int load();          // returns number of malformed rows skipped
    bool save() const;

    int addDoctor(const string& name, const string& specialty, string& err);  // 0 on failure
    bool editDoctor(int id, const string& name, const string& specialty, string& err);
    bool setSchedule(int id, const array<bool, 7>& days, const string& start,
                     const string& end, int slotMinutes, string& err);
    bool addOffDate(int id, const string& date, string& err);
    bool removeOffDate(int id, const string& date, string& err);

    const Doctor* findById(int id) const;
    const vector<Doctor>& all() const { return doctors_; }

private:
    Doctor* findMutable(int id);

    vector<Doctor> doctors_;
    string file_;
    int nextId_;
};

#endif

