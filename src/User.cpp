#include "User.h"
#include "Utils.h"
using namespace std;

string roleToString(Role r) {
    switch (r) {
        case Role::ADMIN: return "Administrator";
        case Role::RECEPTIONIST: return "Receptionist";
        case Role::DOCTOR: return "Doctor";
    }
    return "Unknown";
}

bool roleFromString(const string& s, Role& out) {
    string l = Utils::toLower(s);
    if (l == "administrator" || l == "admin") { out = Role::ADMIN; return true; }
    if (l == "receptionist") { out = Role::RECEPTIONIST; return true; }
    if (l == "doctor") { out = Role::DOCTOR; return true; }
    return false;
}

User::User()
    : id_(0), role_(Role::RECEPTIONIST), active_(false), doctorId_(0) {}

User::User(int id, const string& username, const string& passwordHash,
           Role role, const string& fullName, bool active, int doctorId)
    : id_(id), username_(username), passwordHash_(passwordHash), role_(role),
      fullName_(fullName), active_(active), doctorId_(doctorId) {}

void User::setPassword(const string& plain) {
    passwordHash_ = Utils::hashPassword(plain, Utils::toLower(username_));
}

bool User::checkPassword(const string& plain) const {
    return passwordHash_ == Utils::hashPassword(plain, Utils::toLower(username_));
}

string User::csvHeader() {
    return "id,username,passwordHash,role,fullName,active,doctorId";
}

string User::toCSV() const {
    return Utils::joinCSV({to_string(id_), username_, passwordHash_, roleToString(role_),
                           fullName_, active_ ? "1" : "0", to_string(doctorId_)});
}

bool User::fromCSV(const string& line, User& out) {
    auto f = Utils::splitCSV(line);
    if (f.size() != 7) return false;
    int id, doctorId;
    Role role;
    if (!Utils::toInt(f[0], id) || id <= 0) return false;
    if (!roleFromString(f[3], role)) return false;
    if (f[5] != "0" && f[5] != "1") return false;
    if (!Utils::toInt(f[6], doctorId) || doctorId < 0) return false;
    out = User(id, f[1], f[2], role, f[4], f[5] == "1", doctorId);
    return true;
}

