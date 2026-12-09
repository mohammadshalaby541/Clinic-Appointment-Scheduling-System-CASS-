#include "Appointment.h"
#include "Utils.h"
using namespace std;

string statusToString(AppointmentStatus s) {
    switch (s) {
        case AppointmentStatus::BOOKED: return "Booked";
        case AppointmentStatus::CHECKED_IN: return "Checked in";
        case AppointmentStatus::COMPLETED: return "Completed";
        case AppointmentStatus::CANCELLED: return "Cancelled";
        case AppointmentStatus::NO_SHOW: return "No show";
    }
    return "Unknown";
}

bool statusFromString(const string& s, AppointmentStatus& out) {
    string l = Utils::toLower(s);
    if (l == "booked") { out = AppointmentStatus::BOOKED; return true; }
    if (l == "checked in") { out = AppointmentStatus::CHECKED_IN; return true; }
    if (l == "completed") { out = AppointmentStatus::COMPLETED; return true; }
    if (l == "cancelled") { out = AppointmentStatus::CANCELLED; return true; }
    if (l == "no show") { out = AppointmentStatus::NO_SHOW; return true; }
    return false;
}

// Keeps all permitted appointment status changes in one place.
bool isValidTransition(AppointmentStatus from, AppointmentStatus to) {
    using S = AppointmentStatus;
    if (from == S::BOOKED && (to == S::CHECKED_IN || to == S::CANCELLED || to == S::NO_SHOW)) return true;
    if (from == S::CHECKED_IN && to == S::COMPLETED) return true;
    return false;
}

Appointment::Appointment()
    : id_(0), patientId_(0), doctorId_(0), status_(AppointmentStatus::BOOKED) {}

Appointment::Appointment(int id, int patientId, int doctorId, const string& date,
                         const string& time, AppointmentStatus status, const string& notes)
    : id_(id), patientId_(patientId), doctorId_(doctorId), date_(date), time_(time),
      status_(status), notes_(notes) {}

string Appointment::csvHeader() {
    return "id,patientId,doctorId,date,time,status,notes";
}

string Appointment::toCSV() const {
    return Utils::joinCSV({to_string(id_), to_string(patientId_), to_string(doctorId_),
                           date_, time_, statusToString(status_), notes_});
}

bool Appointment::fromCSV(const string& line, Appointment& out) {
    auto f = Utils::splitCSV(line);
    if (f.size() != 7) return false;
    int id, pid, did;
    AppointmentStatus st;
    if (!Utils::toInt(f[0], id) || id <= 0) return false;
    if (!Utils::toInt(f[1], pid) || pid <= 0) return false;
    if (!Utils::toInt(f[2], did) || did <= 0) return false;
    if (!Utils::isValidDate(f[3]) || !Utils::isValidTime(f[4])) return false;
    if (!statusFromString(f[5], st)) return false;
    out = Appointment(id, pid, did, f[3], f[4], st, f[6]);
    return true;
}

