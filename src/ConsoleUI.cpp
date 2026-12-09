#include "ConsoleUI.h"
#include "Input.h"
#include "ReportGenerator.h"
#include "Utils.h"

#include <algorithm>
#include <iostream>
#include <sstream>
using namespace std;


static const int MAX_ID = 1000000;

// Accepts "1 2 3", "1,2,3" ... (0 = Sunday .. 6 = Saturday)
static bool parseDays(string line, array<bool, 7>& days) {
    replace(line.begin(), line.end(), ',', ' ');
    istringstream in(line);
    string tok;
    days.fill(false);
    bool any = false;
    while (in >> tok) {
        int v;
        if (!Utils::toInt(tok, v) || v < 0 || v > 6) return false;
        days[v] = true;
        any = true;
    }
    return any;
}

static string fileStamp() {
    string t = Utils::nowTime();
    t.erase(remove(t.begin(), t.end(), ':'), t.end());
    return Utils::todayDate() + "_" + t;
}

ConsoleUI::ConsoleUI(UserManager& users, PatientManager& patients, DoctorManager& doctors,
                     AppointmentManager& appointments)
    : users_(users), patients_(patients), doctors_(doctors), appts_(appointments) {}

void ConsoleUI::header(const string& title) { cout << "\n=== " << title << " ===\n"; }
void ConsoleUI::showError(const string& msg) const { cout << "  [X] " << msg << "\n"; }

// =====================================================================
//  Session
// =====================================================================

void ConsoleUI::run() {
    while (true) {
        header("CASS - Clinic Appointment Scheduling System");
        cout << "1. Login\n0. Exit\n";
        if (Input::readInt("Choose: ", 0, 1) == 0) break;
        if (!login()) continue;

        switch (session_.role()) {
            case Role::ADMIN: adminMenu(); break;
            case Role::RECEPTIONIST: receptionistMenu(); break;
            case Role::DOCTOR: doctorMenu(); break;
        }
        cout << "\nLogged out.\n";
    }
    cout << "Goodbye.\n";
}

bool ConsoleUI::login() {
    for (int attempt = 1; attempt <= 3; ++attempt) {
        string username = Input::readLine("Username: ");
        string password = Input::readLine("Password: ");
        string err;
        const User* user = users_.authenticate(username, password, err);
        if (user) {
            session_ = *user;
            cout << "\nWelcome, " << session_.fullName() << " (" << roleToString(session_.role()) << ")\n";
            if (session_.username() == "admin" && password == "admin123") {
                cout << "You are still using the default password. Please change it now.\n";
                changePasswordFlow();
            }
            return true;
        }
        showError(err);
        if (attempt < 3) cout << "Try again (" << 3 - attempt << " attempt(s) left).\n";
    }
    cout << "Too many failed attempts.\n";
    return false;
}

void ConsoleUI::changePasswordFlow() {
    header("Change password");
    string oldPw = Input::readLine("Current password: ");
    string newPw = Input::readLine("New password (min 6 characters): ");
    string again = Input::readLine("Repeat new password: ");
    if (newPw != again) { showError("The two new passwords do not match."); return; }
    string err;
    if (users_.changeOwnPassword(session_.id(), oldPw, newPw, err)) {
        cout << "  [OK] Password changed.\n";
        const User* fresh = users_.findById(session_.id());
        if (fresh) session_ = *fresh;
    } else showError(err);
}

// =====================================================================
//  Shared helpers
// =====================================================================

void ConsoleUI::printPatients(const vector<Patient>& list) const {
    if (list.empty()) { cout << "  (no patients)\n"; return; }
    cout << "  " << Utils::pad("ID", 6) << Utils::pad("Name", 24) << Utils::pad("Age", 5)
         << Utils::pad("Gender", 8) << Utils::pad("Phone", 16) << "Address\n";
    cout << "  " << string(80, '-') << "\n";
    for (const auto& p : list)
        cout << "  " << Utils::pad(to_string(p.id()), 6) << Utils::pad(p.name(), 24)
             << Utils::pad(to_string(p.age()), 5) << Utils::pad(p.gender(), 8)
             << Utils::pad(p.phone(), 16) << p.address() << "\n";
}

int ConsoleUI::selectPatient() {
    string q = Input::readLine("Search patient by name, ID or phone (blank = cancel): ");
    if (q.empty()) return 0;
    auto results = patients_.search(q);
    if (results.empty()) { showError("No patient matches that search."); return 0; }
    printPatients(results);
    if (results.size() == 1) {
        return Input::confirm("Use this patient?") ? results[0].id() : 0;
    }
    while (true) {
        int id = Input::readInt("Enter the patient ID from the list (0 = cancel): ", 0, MAX_ID);
        if (id == 0) return 0;
        for (const auto& p : results) if (p.id() == id) return id;
        showError("That ID is not in the search results.");
    }
}

int ConsoleUI::selectDoctor() {
    if (doctors_.all().empty()) { showError("No doctors are registered yet."); return 0; }
    listDoctors();
    while (true) {
        int id = Input::readInt("Doctor ID (0 = cancel): ", 0, MAX_ID);
        if (id == 0) return 0;
        if (doctors_.findById(id)) return id;
        showError("No doctor with that ID.");
    }
}

int ConsoleUI::chooseAppointmentOf(int patientId, const vector<AppointmentStatus>& allowed) {
    vector<Appointment> list;
    for (const auto& a : appts_.history(patientId))
        if (find(allowed.begin(), allowed.end(), a.status()) != allowed.end()) list.push_back(a);
    if (list.empty()) {
        cout << "  This patient has no appointments in a state that allows this action.\n";
        return 0;
    }
    cout << ReportGenerator::appointmentTable(list, doctors_, patients_);
    while (true) {
        int id = Input::readInt("Appointment ID (0 = cancel): ", 0, MAX_ID);
        if (id == 0) return 0;
        for (const auto& a : list) if (a.id() == id) return id;
        showError("That ID is not in the list above.");
    }
}

string ConsoleUI::pickSlot(int doctorId, const string& date) {
    auto slots = appts_.availableSlots(doctorId, date);
    if (slots.empty()) {
        showError("No free slots on " + date + " (not a working day, off day, fully booked, or in the past).");
        return "";
    }
    cout << "Available slots on " << Utils::dayName(Utils::dayOfWeek(date)) << " " << date << ":\n";
    for (size_t i = 0; i < slots.size(); ++i) {
        cout << "  " << Utils::pad("[" + to_string(i + 1) + "]", 6) << slots[i];
        if ((i + 1) % 4 == 0 || i + 1 == slots.size()) cout << "\n";
    }
    int n = Input::readInt("Choose slot number (0 = cancel): ", 0, static_cast<int>(slots.size()));
    return n == 0 ? "" : slots[n - 1];
}

// =====================================================================
//  Administrator
// =====================================================================

void ConsoleUI::adminMenu() {
    while (true) {
        header("Administrator Menu - " + session_.fullName());
        cout << "1. Manage user accounts\n2. Manage doctors and schedules\n3. Reports\n"
                "4. Change my password\n0. Logout\n";
        switch (Input::readInt("Choose: ", 0, 4)) {
            case 1: manageUsersMenu(); break;
            case 2: manageDoctorsMenu(); break;
            case 3: reportsMenu(); break;
            case 4: changePasswordFlow(); break;
            case 0: return;
        }
    }
}

void ConsoleUI::manageUsersMenu() {
    while (true) {
        header("User Accounts");
        cout << "1. List accounts\n2. Add account\n3. Edit account\n4. Activate / deactivate account\n0. Back\n";
        switch (Input::readInt("Choose: ", 0, 4)) {
            case 1: listUsers(); break;
            case 2: addUserFlow(); break;
            case 3: editUserFlow(); break;
            case 4: toggleUserFlow(); break;
            case 0: return;
        }
    }
}

void ConsoleUI::listUsers() const {
    cout << "  " << Utils::pad("ID", 5) << Utils::pad("Username", 16) << Utils::pad("Full name", 24)
         << Utils::pad("Role", 14) << Utils::pad("Status", 10) << "Doctor ID\n";
    cout << "  " << string(76, '-') << "\n";
    for (const auto& u : users_.all())
        cout << "  " << Utils::pad(to_string(u.id()), 5) << Utils::pad(u.username(), 16)
             << Utils::pad(u.fullName(), 24) << Utils::pad(roleToString(u.role()), 14)
             << Utils::pad(u.isActive() ? "Active" : "Inactive", 10)
             << (u.doctorId() ? to_string(u.doctorId()) : "-") << "\n";
}

void ConsoleUI::addUserFlow() {
    header("Add user account");
    string username = Input::readNonEmpty("Username (3-20 letters/digits/_): ");
    string fullName = Input::readNonEmpty("Full name: ");
    string password = Input::readLine("Password (min 6 characters): ");
    cout << "Role: 1. Administrator  2. Receptionist  3. Doctor\n";
    int r = Input::readInt("Choose role: ", 1, 3);
    Role role = (r == 1) ? Role::ADMIN : (r == 2) ? Role::RECEPTIONIST : Role::DOCTOR;

    int doctorId = 0;
    if (role == Role::DOCTOR) {
        if (doctors_.all().empty()) {
            showError("Create a doctor profile first (Manage doctors and schedules).");
            return;
        }
        listDoctors();
        doctorId = Input::readInt("Doctor profile ID to link this account to: ", 1, MAX_ID);
    }
    string err;
    int id = users_.addUser(username, password, fullName, role, doctorId, err);
    if (id) cout << "  [OK] Account created (ID " << id << ").\n";
    else showError(err);
}

void ConsoleUI::editUserFlow() {
    header("Edit user account");
    listUsers();
    int id = Input::readInt("User ID to edit (0 = back): ", 0, MAX_ID);
    if (id == 0) return;
    const User* u = users_.findById(id);
    if (!u) { showError("User not found."); return; }

    string fullName = Input::readLine("Full name [" + u->fullName() + "] (blank = keep): ");
    if (fullName.empty()) fullName = u->fullName();
    string newPw = Input::readLine("New password (blank = keep): ");
    cout << "Role: 1. Administrator  2. Receptionist  3. Doctor  0. Keep (" << roleToString(u->role()) << ")\n";
    int r = Input::readInt("Choose: ", 0, 3);
    Role role = u->role();
    if (r == 1) role = Role::ADMIN;
    else if (r == 2) role = Role::RECEPTIONIST;
    else if (r == 3) role = Role::DOCTOR;

    int doctorId = u->doctorId();
    if (role == Role::DOCTOR) {
        listDoctors();
        string s = Input::readLine("Doctor profile ID [" + to_string(doctorId) + "] (blank = keep): ");
        if (!s.empty() && !Utils::toInt(s, doctorId)) { showError("Invalid doctor ID."); return; }
    }
    string err;
    if (users_.editUser(id, fullName, newPw, role, doctorId, err)) cout << "  [OK] Account updated.\n";
    else showError(err);
}

void ConsoleUI::toggleUserFlow() {
    header("Activate / deactivate account");
    listUsers();
    int id = Input::readInt("User ID (0 = back): ", 0, MAX_ID);
    if (id == 0) return;
    const User* u = users_.findById(id);
    if (!u) { showError("User not found."); return; }
    bool makeActive = !u->isActive();
    string prompt = makeActive ? "Activate " : "Deactivate ";
    if (!Input::confirm(prompt + u->username() + "?")) return;
    string err;
    if (users_.setActive(id, makeActive, session_.id(), err))
        cout << "  [OK] Account " << (makeActive ? "activated" : "deactivated") << ".\n";
    else showError(err);
}

void ConsoleUI::manageDoctorsMenu() {
    while (true) {
        header("Doctors and Schedules");
        cout << "1. List doctors\n2. Add doctor profile\n3. Edit doctor profile\n"
                "4. Set weekly working days / hours / slot length\n5. Add an off day\n"
                "6. Remove an off day\n7. View a doctor's slots for a date\n0. Back\n";
        switch (Input::readInt("Choose: ", 0, 7)) {
            case 1: listDoctors(); break;
            case 2: addDoctorFlow(); break;
            case 3: editDoctorFlow(); break;
            case 4: setScheduleFlow(); break;
            case 5: addOffDayFlow(); break;
            case 6: removeOffDayFlow(); break;
            case 7: viewDoctorScheduleFlow(); break;
            case 0: return;
        }
    }
}

void ConsoleUI::listDoctors() const {
    if (doctors_.all().empty()) { cout << "  (no doctors registered)\n"; return; }
    cout << "  " << Utils::pad("ID", 5) << Utils::pad("Name", 22) << Utils::pad("Specialty", 18)
         << Utils::pad("Working days", 24) << Utils::pad("Hours", 13) << Utils::pad("Slot", 7) << "Off days\n";
    cout << "  " << string(96, '-') << "\n";
    for (const auto& d : doctors_.all())
        cout << "  " << Utils::pad(to_string(d.id()), 5) << Utils::pad(d.name(), 22)
             << Utils::pad(d.specialty(), 18) << Utils::pad(d.workDaysString(), 24)
             << Utils::pad(d.startTime() + "-" + d.endTime(), 13)
             << Utils::pad(to_string(d.slotMinutes()) + "m", 7) << d.offDates().size() << "\n";
}

void ConsoleUI::addDoctorFlow() {
    header("Add doctor profile");
    string name = Input::readNonEmpty("Doctor name: ");
    string specialty = Input::readNonEmpty("Specialty: ");
    string err;
    int id = doctors_.addDoctor(name, specialty, err);
    if (id) {
        cout << "  [OK] Doctor added (ID " << id << "). Default schedule: Mon-Fri 09:00-17:00, 30-minute slots.\n"
                "       Use 'Set weekly working days / hours / slot length' to change it.\n";
    } else showError(err);
}

void ConsoleUI::editDoctorFlow() {
    header("Edit doctor profile");
    int id = selectDoctor();
    if (id == 0) return;
    const Doctor* d = doctors_.findById(id);
    string name = Input::readLine("Name [" + d->name() + "] (blank = keep): ");
    if (name.empty()) name = d->name();
    string specialty = Input::readLine("Specialty [" + d->specialty() + "] (blank = keep): ");
    if (specialty.empty()) specialty = d->specialty();
    string err;
    if (doctors_.editDoctor(id, name, specialty, err)) cout << "  [OK] Doctor profile updated.\n";
    else showError(err);
}

void ConsoleUI::setScheduleFlow() {
    header("Set weekly schedule");
    int id = selectDoctor();
    if (id == 0) return;
    cout << "Days: 0=Sun 1=Mon 2=Tue 3=Wed 4=Thu 5=Fri 6=Sat\n";
    array<bool, 7> days{};
    while (true) {
        string line = Input::readNonEmpty("Working days (e.g. 0 1 2 3 4): ");
        if (parseDays(line, days)) break;
        showError("Enter day numbers between 0 and 6, separated by spaces.");
    }
    string start = Input::readTime("Start time (HH:MM): ");
    string end = Input::readTime("End time (HH:MM): ");
    int slot = Input::readInt("Slot length in minutes (5-120): ", 5, 120);
    string err;
    if (doctors_.setSchedule(id, days, start, end, slot, err))
        cout << "  [OK] Schedule updated. Existing bookings are not moved automatically;\n"
                "       review them under Reports > Filter appointments.\n";
    else showError(err);
}

void ConsoleUI::addOffDayFlow() {
    header("Add off day");
    int id = selectDoctor();
    if (id == 0) return;
    string date = Input::readDate("Off day date (YYYY-MM-DD): ");
    string err;
    if (doctors_.addOffDate(id, date, err)) {
        cout << "  [OK] Off day added. No new bookings can be made on that date.\n";
        int n = appts_.countActive(id, date);
        if (n > 0)
            cout << "  [!] " << n << " existing appointment(s) fall on that date. "
                    "The receptionist should reschedule or cancel them.\n";
    } else showError(err);
}

void ConsoleUI::removeOffDayFlow() {
    header("Remove off day");
    int id = selectDoctor();
    if (id == 0) return;
    const Doctor* d = doctors_.findById(id);
    if (d->offDates().empty()) { cout << "  This doctor has no off days.\n"; return; }
    cout << "  Off days: " << Utils::join(d->offDates(), ' ') << "\n";
    string date = Input::readDate("Date to remove (YYYY-MM-DD): ");
    string err;
    if (doctors_.removeOffDate(id, date, err)) cout << "  [OK] Off day removed.\n";
    else showError(err);
}

void ConsoleUI::viewDoctorScheduleFlow() {
    header("Doctor slots for a date");
    int id = selectDoctor();
    if (id == 0) return;
    string date = Input::readDate("Date (YYYY-MM-DD, blank = today): ", Utils::todayDate());
    const Doctor* d = doctors_.findById(id);
    if (!d->isWorkingDate(date)) {
        cout << "  Dr. " << d->name() << " is not working on " << Utils::dayName(Utils::dayOfWeek(date))
             << " " << date << (d->isOffDate(date) ? " (off day)" : " (not a working weekday)") << ".\n";
        return;
    }
    auto all = d->generateSlots(date);
    auto free = appts_.availableSlots(id, date);
    cout << "  " << all.size() << " slot(s) in total, " << free.size() << " still free.\n  Free:";
    for (const auto& s : free) cout << " " << s;
    cout << "\n";
}

// =====================================================================
//  Reports
// =====================================================================

void ConsoleUI::reportsMenu() {
    bool isAdmin = (session_.role() == Role::ADMIN);
    while (true) {
        header("Reports");
        cout << "1. Daily visit schedule\n2. Filter appointments (date / doctor / status)\n";
        if (isAdmin) cout << "3. Appointments per doctor + cancellation / no-show summary\n";
        cout << "0. Back\n";
        switch (Input::readInt("Choose: ", 0, isAdmin ? 3 : 2)) {
            case 1: dailyReportFlow(); break;
            case 2: filterFlow(); break;
            case 3: summaryFlow(); break;
            case 0: return;
        }
    }
}

void ConsoleUI::offerSave(const string& fileName, const string& content) {
    if (!Input::confirm("Save this report to a text file?")) return;
    string path, err;
    if (ReportGenerator::saveReport(fileName, content, path, err)) cout << "  [OK] Saved to " << path << "\n";
    else showError(err);
}

void ConsoleUI::dailyReportFlow() {
    string date = Input::readDate("Date (YYYY-MM-DD, blank = today): ", Utils::todayDate());
    AppointmentFilter f;
    f.date = date;
    string report = ReportGenerator::dailyScheduleReport(date, appts_.filter(f), doctors_, patients_);
    cout << "\n" << report;
    offerSave("daily_schedule_" + date + ".txt", report);
}

void ConsoleUI::filterFlow() {
    header("Filter appointments");
    AppointmentFilter f;

    string d = Input::readLine("Date (YYYY-MM-DD, blank = any): ");
    if (!d.empty()) {
        if (!Utils::isValidDate(d)) { showError("Invalid date."); return; }
        f.date = d;
    }
    string ds = Input::readLine("Doctor ID (blank = any): ");
    if (!ds.empty()) {
        int v;
        if (!Utils::toInt(ds, v) || !doctors_.findById(v)) { showError("Doctor not found."); return; }
        f.doctorId = v;
    }
    cout << "Status: 1. Booked  2. Checked in  3. Completed  4. Cancelled  5. No show\n";
    string ss = Input::readLine("Status (1-5, blank = any): ");
    if (!ss.empty()) {
        int v;
        if (!Utils::toInt(ss, v) || v < 1 || v > 5) { showError("Invalid status."); return; }
        f.hasStatus = true;
        f.status = static_cast<AppointmentStatus>(v - 1);
    }

    string table = ReportGenerator::appointmentTable(appts_.filter(f), doctors_, patients_);
    cout << "\n" << table;
    offerSave("filtered_appointments_" + fileStamp() + ".txt", table);
}

void ConsoleUI::summaryFlow() {
    string report = ReportGenerator::doctorSummaryReport(appts_.statsPerDoctor(), doctors_);
    cout << "\n" << report;
    offerSave("doctor_summary_" + fileStamp() + ".txt", report);
}

// =====================================================================
//  Receptionist
// =====================================================================

void ConsoleUI::receptionistMenu() {
    while (true) {
        header("Receptionist Menu - " + session_.fullName());
        cout << " 1. Register new patient\n 2. Search / edit patient\n 3. Patient appointment history\n"
                " 4. View a doctor's available slots\n 5. Book appointment\n 6. Reschedule appointment\n"
                " 7. Cancel appointment\n 8. Check in patient\n 9. Mark appointment as no-show\n"
                "10. Reports and filters\n11. Change my password\n 0. Logout\n";
        switch (Input::readInt("Choose: ", 0, 11)) {
            case 1: registerPatientFlow(); break;
            case 2: searchPatientFlow(); break;
            case 3: patientHistoryFlow(); break;
            case 4: availableSlotsFlow(); break;
            case 5: bookAppointmentFlow(); break;
            case 6: rescheduleFlow(); break;
            case 7: statusChangeFlow(AppointmentStatus::CANCELLED); break;
            case 8: statusChangeFlow(AppointmentStatus::CHECKED_IN); break;
            case 9: statusChangeFlow(AppointmentStatus::NO_SHOW); break;
            case 10: reportsMenu(); break;
            case 11: changePasswordFlow(); break;
            case 0: return;
        }
    }
}

void ConsoleUI::registerPatientFlow() {
    header("Register new patient");
    string name = Input::readNonEmpty("Full name: ");
    int age = Input::readInt("Age (0-120): ", 0, 120);
    cout << "Gender: 1. Male  2. Female  3. Other\n";
    int g = Input::readInt("Choose: ", 1, 3);
    string gender = (g == 1) ? "Male" : (g == 2) ? "Female" : "Other";
    string phone = Input::readNonEmpty("Phone (digits, optional leading +): ");
    string address = Input::readNonEmpty("Address: ");
    string err;
    int id = patients_.addPatient(name, age, gender, phone, address, err);
    if (id) cout << "  [OK] Patient registered. Patient ID: " << id << "\n";
    else showError(err);
}

void ConsoleUI::searchPatientFlow() {
    header("Search patients");
    string q = Input::readNonEmpty("Name, ID or phone: ");
    auto results = patients_.search(q);
    printPatients(results);
    if (results.empty()) return;
    int id = Input::readInt("Patient ID to edit (0 = back): ", 0, MAX_ID);
    if (id == 0) return;
    for (const auto& p : results)
        if (p.id() == id) { editPatientFlow(id); return; }
    showError("That ID is not in the search results.");
}

void ConsoleUI::editPatientFlow(int patientId) {
    const Patient* p = patients_.findById(patientId);
    if (!p) { showError("Patient not found."); return; }
    header("Edit patient #" + to_string(patientId));
    string name = p->name(), gender = p->gender(), phone = p->phone(), address = p->address();
    int age = p->age();

    string s = Input::readLine("Name [" + name + "] (blank = keep): ");
    if (!s.empty()) name = s;
    s = Input::readLine("Age [" + to_string(age) + "] (blank = keep): ");
    if (!s.empty() && !Utils::toInt(s, age)) { showError("Age must be a number."); return; }
    cout << "Gender: 1. Male  2. Female  3. Other  0. Keep (" << gender << ")\n";
    int g = Input::readInt("Choose: ", 0, 3);
    if (g == 1) gender = "Male";
    else if (g == 2) gender = "Female";
    else if (g == 3) gender = "Other";
    s = Input::readLine("Phone [" + phone + "] (blank = keep): ");
    if (!s.empty()) phone = s;
    s = Input::readLine("Address [" + address + "] (blank = keep): ");
    if (!s.empty()) address = s;

    string err;
    if (patients_.updatePatient(patientId, name, age, gender, phone, address, err))
        cout << "  [OK] Patient updated.\n";
    else showError(err);
}

void ConsoleUI::patientHistoryFlow() {
    header("Patient appointment history");
    int pid = selectPatient();
    if (pid == 0) return;
    cout << "\nHistory for " << patients_.findById(pid)->name() << ":\n";
    cout << ReportGenerator::appointmentTable(appts_.history(pid), doctors_, patients_);
}

void ConsoleUI::availableSlotsFlow() {
    header("Available slots");
    int did = selectDoctor();
    if (did == 0) return;
    string date = Input::readDate("Date (YYYY-MM-DD, blank = today): ", Utils::todayDate());
    auto slots = appts_.availableSlots(did, date);
    if (slots.empty()) {
        showError("No free slots on " + date + " (not a working day, off day, fully booked, or in the past).");
        return;
    }
    cout << "  Free slots on " << Utils::dayName(Utils::dayOfWeek(date)) << " " << date << ":\n  ";
    for (const auto& s : slots) cout << s << "  ";
    cout << "\n";
}

void ConsoleUI::bookAppointmentFlow() {
    header("Book appointment");
    int pid = selectPatient();
    if (pid == 0) return;
    int did = selectDoctor();
    if (did == 0) return;
    string date = Input::readDate("Appointment date (YYYY-MM-DD): ");
    string time = pickSlot(did, date);
    if (time.empty()) return;

    cout << "Book " << patients_.findById(pid)->name() << " with Dr. " << doctors_.findById(did)->name()
         << " on " << date << " at " << time << "\n";
    if (!Input::confirm("Confirm booking?")) { cout << "  Booking cancelled.\n"; return; }
    string err;
    int id = appts_.book(pid, did, date, time, err);
    if (id) cout << "  [OK] Appointment booked. Appointment ID: " << id << "\n";
    else showError(err);
}

void ConsoleUI::rescheduleFlow() {
    header("Reschedule appointment");
    int pid = selectPatient();
    if (pid == 0) return;
    int aid = chooseAppointmentOf(pid, {AppointmentStatus::BOOKED});
    if (aid == 0) return;
    int did = appts_.findById(aid)->doctorId();
    string date = Input::readDate("New date (YYYY-MM-DD): ");
    string time = pickSlot(did, date);
    if (time.empty()) return;
    string err;
    if (appts_.reschedule(aid, date, time, err))
        cout << "  [OK] Appointment " << aid << " moved to " << date << " " << time << ". The old slot is free again.\n";
    else showError(err);
}

void ConsoleUI::statusChangeFlow(AppointmentStatus target) {
    string verb = (target == AppointmentStatus::CANCELLED) ? "Cancel appointment"
                : (target == AppointmentStatus::CHECKED_IN) ? "Check in patient"
                : "Mark as no-show";
    header(verb);
    int pid = selectPatient();
    if (pid == 0) return;
    int aid = chooseAppointmentOf(pid, {AppointmentStatus::BOOKED});   // only Booked can move to these states
    if (aid == 0) return;
    if (!Input::confirm(verb + " for appointment " + to_string(aid) + "?")) return;
    string err;
    if (appts_.changeStatus(aid, target, session_.role(), 0, err))
        cout << "  [OK] Status is now '" << statusToString(target) << "'.\n";
    else showError(err);
}

// =====================================================================
//  Doctor
// =====================================================================

void ConsoleUI::doctorMenu() {
    if (!doctors_.findById(session_.doctorId())) {
        showError("Your account is not linked to a doctor profile. Please ask the administrator.");
        Input::pause();
        return;
    }
    while (true) {
        header("Doctor Menu - Dr. " + doctors_.findById(session_.doctorId())->name());
        cout << "1. Today's schedule\n2. Schedule for a date\n3. Weekly schedule (7 days)\n"
                "4. Complete a visit\n5. Add / update visit note\n6. Change my password\n0. Logout\n";
        switch (Input::readInt("Choose: ", 0, 6)) {
            case 1: doctorScheduleFlow(Utils::todayDate()); break;
            case 2: doctorScheduleFlow(Input::readDate("Date (YYYY-MM-DD): ")); break;
            case 3: doctorWeeklyFlow(); break;
            case 4: completeVisitFlow(); break;
            case 5: addNoteFlow(); break;
            case 6: changePasswordFlow(); break;
            case 0: return;
        }
    }
}

void ConsoleUI::doctorScheduleFlow(const string& date) {
    const Doctor* me = doctors_.findById(session_.doctorId());
    header("Schedule - " + Utils::dayName(Utils::dayOfWeek(date)) + " " + date);
    if (!me->isWorkingDate(date))
        cout << "  (You are " << (me->isOffDate(date) ? "off on this date" : "not scheduled to work on this weekday") << ")\n";
    cout << ReportGenerator::appointmentTable(appts_.forDoctorOnDate(me->id(), date), doctors_, patients_);
}

void ConsoleUI::doctorWeeklyFlow() {
    string start = Input::readDate("Week starting (YYYY-MM-DD, blank = today): ", Utils::todayDate());
    for (int i = 0; i < 7; ++i) doctorScheduleFlow(Utils::addDays(start, i));
}

void ConsoleUI::completeVisitFlow() {
    header("Complete a visit");
    int did = session_.doctorId();
    string date = Input::readDate("Date (YYYY-MM-DD, blank = today): ", Utils::todayDate());
    vector<Appointment> waiting;
    for (const auto& a : appts_.forDoctorOnDate(did, date))
        if (a.status() == AppointmentStatus::CHECKED_IN) waiting.push_back(a);
    if (waiting.empty()) {
        cout << "  No checked-in patients on " << date << ". (The receptionist must check a patient in first.)\n";
        return;
    }
    cout << ReportGenerator::appointmentTable(waiting, doctors_, patients_);
    int aid = 0;
    while (true) {
        aid = Input::readInt("Appointment ID to complete (0 = cancel): ", 0, MAX_ID);
        if (aid == 0) return;
        bool inList = any_of(waiting.begin(), waiting.end(), [aid](const Appointment& a) { return a.id() == aid; });
        if (inList) break;
        showError("That ID is not in the list above.");
    }
    string note = Input::readLine("Short visit note (optional, max 200 chars): ");
    string err;
    if (!appts_.changeStatus(aid, AppointmentStatus::COMPLETED, Role::DOCTOR, did, err)) { showError(err); return; }
    cout << "  [OK] Visit marked as Completed.\n";
    if (!note.empty()) {
        if (appts_.addNote(aid, note, did, err)) cout << "  [OK] Note saved.\n";
        else showError(err);
    }
}

void ConsoleUI::addNoteFlow() {
    header("Add / update visit note");
    int did = session_.doctorId();
    string date = Input::readDate("Date (YYYY-MM-DD, blank = today): ", Utils::todayDate());
    vector<Appointment> eligible;
    for (const auto& a : appts_.forDoctorOnDate(did, date))
        if (a.status() == AppointmentStatus::CHECKED_IN || a.status() == AppointmentStatus::COMPLETED)
            eligible.push_back(a);
    if (eligible.empty()) { cout << "  No checked-in or completed visits on " << date << ".\n"; return; }
    cout << ReportGenerator::appointmentTable(eligible, doctors_, patients_);
    int aid = 0;
    while (true) {
        aid = Input::readInt("Appointment ID (0 = cancel): ", 0, MAX_ID);
        if (aid == 0) return;
        bool inList = any_of(eligible.begin(), eligible.end(), [aid](const Appointment& a) { return a.id() == aid; });
        if (inList) break;
        showError("That ID is not in the list above.");
    }
    string note = Input::readNonEmpty("Note (max 200 chars): ");
    string err;
    if (appts_.addNote(aid, note, did, err)) cout << "  [OK] Note saved.\n";
    else showError(err);
}


