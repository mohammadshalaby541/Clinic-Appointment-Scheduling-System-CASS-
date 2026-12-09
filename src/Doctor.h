// Doctor.h - doctor profile + weekly working schedule + off days
#ifndef DOCTOR_H
#define DOCTOR_H

#include <array>
#include <string>
#include <vector>
using namespace std;

class Doctor {
public:
    Doctor();
    Doctor(int id, const string& name, const string& specialty);

    int id() const { return id_; }
    const string& name() const { return name_; }
    const string& specialty() const { return specialty_; }
    const array<bool, 7>& workDays() const { return workDays_; }   // index 0 = Sunday
    const string& startTime() const { return startTime_; }
    const string& endTime() const { return endTime_; }
    int slotMinutes() const { return slotMinutes_; }
    const vector<string>& offDates() const { return offDates_; }

    void setName(const string& n) { name_ = n; }
    void setSpecialty(const string& s) { specialty_ = s; }
    void setSchedule(const array<bool, 7>& days, const string& start,
                     const string& end, int slotMinutes);
    bool addOffDate(const string& date);       // false if already present
    bool removeOffDate(const string& date);    // false if not present

    bool worksOnWeekday(int dow) const;
    bool isOffDate(const string& date) const;
    bool isWorkingDate(const string& date) const;      // working weekday AND not an off date
    vector<string> generateSlots(const string& date) const;  // every slot start time that day
    string workDaysString() const;                     // "Mon,Tue,Wed"

    static string csvHeader();
    string toCSV() const;
    static bool fromCSV(const string& line, Doctor& out);

private:
    int id_;
    string name_;
    string specialty_;
    array<bool, 7> workDays_;
    string startTime_;
    string endTime_;
    int slotMinutes_;
    vector<string> offDates_;
};

#endif

