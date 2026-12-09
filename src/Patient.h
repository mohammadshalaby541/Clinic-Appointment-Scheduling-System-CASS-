// Patient.h - a registered patient
#ifndef PATIENT_H
#define PATIENT_H

#include <string>
using namespace std;

class Patient {
public:
    Patient();
    Patient(int id, const string& name, int age, const string& gender,
            const string& phone, const string& address);

    int id() const { return id_; }
    const string& name() const { return name_; }
    int age() const { return age_; }
    const string& gender() const { return gender_; }
    const string& phone() const { return phone_; }
    const string& address() const { return address_; }

    void setName(const string& n) { name_ = n; }
    void setAge(int a) { age_ = a; }
    void setGender(const string& g) { gender_ = g; }
    void setPhone(const string& p) { phone_ = p; }
    void setAddress(const string& a) { address_ = a; }

    static string csvHeader();
    string toCSV() const;
    static bool fromCSV(const string& line, Patient& out);

private:
    int id_;
    string name_;
    int age_;
    string gender_;
    string phone_;
    string address_;
};

#endif

