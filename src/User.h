// User.h - a system account (Administrator, Receptionist or Doctor)
#ifndef USER_H
#define USER_H

#include <string>
using namespace std;

enum class Role { ADMIN, RECEPTIONIST, DOCTOR };

string roleToString(Role r);
bool roleFromString(const string& s, Role& out);

class User {
public:
    User();
    User(int id, const string& username, const string& passwordHash,
         Role role, const string& fullName, bool active, int doctorId);

    int id() const { return id_; }
    const string& username() const { return username_; }
    const string& passwordHash() const { return passwordHash_; }
    Role role() const { return role_; }
    const string& fullName() const { return fullName_; }
    bool isActive() const { return active_; }
    int doctorId() const { return doctorId_; }   // linked Doctor profile (0 if not a doctor)

    void setFullName(const string& n) { fullName_ = n; }
    void setRole(Role r) { role_ = r; }
    void setActive(bool a) { active_ = a; }
    void setDoctorId(int d) { doctorId_ = d; }
    void setPassword(const string& plain);   // stores only the salted hash
    bool checkPassword(const string& plain) const;

    static string csvHeader();
    string toCSV() const;
    static bool fromCSV(const string& line, User& out);

private:
    int id_;
    string username_;
    string passwordHash_;
    Role role_;
    string fullName_;
    bool active_;
    int doctorId_;
};

#endif

