// UserManager.h - accounts, login and role assignment (FR-1, FR-2, FR-3)
#ifndef USERMANAGER_H
#define USERMANAGER_H

#include "DoctorManager.h"
#include "User.h"

#include <string>
#include <vector>
using namespace std;

class UserManager {
public:
    UserManager(const string& file, const DoctorManager& doctors);

    int load();          // returns number of malformed rows skipped
    bool save() const;

    // Creates admin / admin123 on the very first run. Returns true if it was created.
    bool ensureDefaultAdmin();

    // Returns the account on success; nullptr + err on failure. Deactivated accounts are rejected.
    const User* authenticate(const string& username, const string& password, string& err) const;

    int addUser(const string& username, const string& password, const string& fullName,
                Role role, int doctorId, string& err);   // 0 on failure
    // newPassword empty = keep the current password.
    bool editUser(int id, const string& fullName, const string& newPassword,
                  Role role, int doctorId, string& err);
    bool setActive(int id, bool active, int actingUserId, string& err);
    bool changeOwnPassword(int id, const string& oldPassword, const string& newPassword, string& err);

    const User* findById(int id) const;
    const User* findByUsername(const string& username) const;
    const vector<User>& all() const { return users_; }

private:
    User* findMutable(int id);
    int activeAdminCount() const;
    static bool validUsername(const string& u);
    bool checkDoctorLink(Role role, int doctorId, string& err) const;

    vector<User> users_;
    string file_;
    int nextId_;
    const DoctorManager& doctors_;
};

#endif

