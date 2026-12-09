// PatientManager.h - patient registration, search and editing (FR-4, FR-5)
#ifndef PATIENTMANAGER_H
#define PATIENTMANAGER_H

#include "Patient.h"

#include <string>
#include <vector>
using namespace std;

class PatientManager {
public:
    explicit PatientManager(const string& file);

    int load();          // returns number of malformed rows skipped
    bool save() const;

    // gender must be "Male", "Female" or "Other". Returns the new unique ID, or 0 on failure.
    int addPatient(const string& name, int age, const string& gender,
                   const string& phone, const string& address, string& err);
    bool updatePatient(int id, const string& name, int age, const string& gender,
                       const string& phone, const string& address, string& err);

    // Matches by exact ID, name (partial, case-insensitive) or phone (partial).
    vector<Patient> search(const string& query) const;

    const Patient* findById(int id) const;
    const vector<Patient>& all() const { return patients_; }

private:
    static bool validate(const string& name, int age, const string& gender,
                         const string& phone, const string& address, string& err);
    Patient* findMutable(int id);

    vector<Patient> patients_;
    string file_;
    int nextId_;
};

#endif

