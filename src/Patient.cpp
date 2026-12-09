#include "Patient.h"
#include "Utils.h"
using namespace std;

Patient::Patient() : id_(0), age_(0) {}

Patient::Patient(int id, const string& name, int age, const string& gender,
                 const string& phone, const string& address)
    : id_(id), name_(name), age_(age), gender_(gender), phone_(phone), address_(address) {}

string Patient::csvHeader() {
    return "id,name,age,gender,phone,address";
}

string Patient::toCSV() const {
    return Utils::joinCSV({to_string(id_), name_, to_string(age_), gender_, phone_, address_});
}

bool Patient::fromCSV(const string& line, Patient& out) {
    auto f = Utils::splitCSV(line);
    if (f.size() != 6) return false;
    int id, age;
    if (!Utils::toInt(f[0], id) || id <= 0) return false;
    if (!Utils::toInt(f[2], age) || age < 0) return false;
    out = Patient(id, f[1], age, f[3], f[4], f[5]);
    return true;
}

