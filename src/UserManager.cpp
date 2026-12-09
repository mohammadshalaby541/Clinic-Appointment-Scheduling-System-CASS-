#include "UserManager.h"
#include "Utils.h"

#include <algorithm>
#include <cctype>
using namespace std;

static const size_t MIN_PASSWORD_LENGTH = 6;

UserManager::UserManager(const string& file, const DoctorManager& doctors)
    : file_(file), nextId_(1), doctors_(doctors) {}

int UserManager::load() {
    users_.clear();
    nextId_ = 1;
    vector<string> lines;
    if (!Utils::loadLines(file_, lines)) return 0;
    int skipped = 0;
    for (size_t i = 1; i < lines.size(); ++i) {
        User u;
        if (User::fromCSV(lines[i], u)) {
            users_.push_back(u);
            nextId_ = max(nextId_, u.id() + 1);
        } else ++skipped;
    }
    return skipped;
}

bool UserManager::save() const {
    vector<string> lines{User::csvHeader()};
    for (const auto& u : users_) lines.push_back(u.toCSV());
    return Utils::saveLines(file_, lines);
}

bool UserManager::ensureDefaultAdmin() {
    if (!users_.empty()) return false;
    string err;
    return addUser("admin", "admin123", "System Administrator", Role::ADMIN, 0, err) != 0;
}

User* UserManager::findMutable(int id) {
    for (auto& u : users_) if (u.id() == id) return &u;
    return nullptr;
}

const User* UserManager::findById(int id) const {
    for (const auto& u : users_) if (u.id() == id) return &u;
    return nullptr;
}

const User* UserManager::findByUsername(const string& username) const {
    string l = Utils::toLower(username);
    for (const auto& u : users_) if (Utils::toLower(u.username()) == l) return &u;
    return nullptr;
}

int UserManager::activeAdminCount() const {
    int n = 0;
    for (const auto& u : users_) if (u.role() == Role::ADMIN && u.isActive()) ++n;
    return n;
}

bool UserManager::validUsername(const string& u) {
    if (u.size() < 3 || u.size() > 20) return false;
    for (unsigned char c : u)
        if (!isalnum(c) && c != '_') return false;
    return true;
}

bool UserManager::checkDoctorLink(Role role, int doctorId, string& err) const {
    if (role == Role::DOCTOR) {
        if (!doctors_.findById(doctorId)) {
            err = "A Doctor account must be linked to an existing doctor profile.";
            return false;
        }
    }
    return true;
}

const User* UserManager::authenticate(const string& username, const string& password, string& err) const {
    const User* u = findByUsername(username);
    if (!u || !u->checkPassword(password)) {
        err = "Invalid username or password.";   // same message for both: don't reveal which part was wrong
        return nullptr;
    }
    if (!u->isActive()) {
        err = "This account has been deactivated. Contact the administrator.";
        return nullptr;
    }
    return u;
}

int UserManager::addUser(const string& usernameIn, const string& password, const string& fullName,
                         Role role, int doctorId, string& err) {
    string username = Utils::trim(usernameIn);
    if (!validUsername(username)) {
        err = "Username must be 3-20 characters (letters, digits, underscore).";
        return 0;
    }
    if (findByUsername(username)) { err = "That username is already taken."; return 0; }
    if (password.size() < MIN_PASSWORD_LENGTH) {
        err = "Password must be at least 6 characters.";
        return 0;
    }
    if (Utils::trim(fullName).empty()) { err = "Full name cannot be empty."; return 0; }
    if (!checkDoctorLink(role, doctorId, err)) return 0;
    if (role != Role::DOCTOR) doctorId = 0;

    User u(nextId_, username, "", role, Utils::trim(fullName), true, doctorId);
    u.setPassword(password);
    users_.push_back(u);
    if (!save()) {
        users_.pop_back();
        err = "Could not save data to disk.";
        return 0;
    }
    return nextId_++;
}

bool UserManager::editUser(int id, const string& fullName, const string& newPassword,
                           Role role, int doctorId, string& err) {
    User* u = findMutable(id);
    if (!u) { err = "User not found."; return false; }
    if (Utils::trim(fullName).empty()) { err = "Full name cannot be empty."; return false; }
    if (!newPassword.empty() && newPassword.size() < MIN_PASSWORD_LENGTH) {
        err = "Password must be at least 6 characters.";
        return false;
    }
    if (!checkDoctorLink(role, doctorId, err)) return false;
    if (u->role() == Role::ADMIN && u->isActive() && role != Role::ADMIN && activeAdminCount() <= 1) {
        err = "Cannot change the role of the last active administrator.";
        return false;
    }

    User backup = *u;
    u->setFullName(Utils::trim(fullName));
    u->setRole(role);
    u->setDoctorId(role == Role::DOCTOR ? doctorId : 0);
    if (!newPassword.empty()) u->setPassword(newPassword);
    if (!save()) { *u = backup; err = "Could not save data to disk."; return false; }
    return true;
}

bool UserManager::setActive(int id, bool active, int actingUserId, string& err) {
    User* u = findMutable(id);
    if (!u) { err = "User not found."; return false; }
    if (!active) {
        if (id == actingUserId) { err = "You cannot deactivate your own account."; return false; }
        if (u->role() == Role::ADMIN && u->isActive() && activeAdminCount() <= 1) {
            err = "Cannot deactivate the last active administrator.";
            return false;
        }
    }
    bool old = u->isActive();
    u->setActive(active);
    if (!save()) { u->setActive(old); err = "Could not save data to disk."; return false; }
    return true;
}

bool UserManager::changeOwnPassword(int id, const string& oldPassword, const string& newPassword, string& err) {
    User* u = findMutable(id);
    if (!u) { err = "User not found."; return false; }
    if (!u->checkPassword(oldPassword)) { err = "Current password is incorrect."; return false; }
    if (newPassword.size() < MIN_PASSWORD_LENGTH) { err = "Password must be at least 6 characters."; return false; }
    User backup = *u;
    u->setPassword(newPassword);
    if (!save()) { *u = backup; err = "Could not save data to disk."; return false; }
    return true;
}

