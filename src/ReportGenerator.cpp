#include "ReportGenerator.h"
#include "Utils.h"

#include <fstream>
#include <sstream>
using namespace std;


static string patientName(const PatientManager& patients, int id) {
    const Patient* p = patients.findById(id);
    return p ? p->name() : "(unknown)";
}

static string doctorName(const DoctorManager& doctors, int id) {
    const Doctor* d = doctors.findById(id);
    return d ? ("Dr. " + d->name()) : "(unknown)";
}

string ReportGenerator::appointmentTable(const vector<Appointment>& list,
                                              const DoctorManager& doctors, const PatientManager& patients) {
    ostringstream os;
    if (list.empty()) {
        os << "  (no appointments)\n";
        return os.str();
    }
    os << "  " << Utils::pad("ID", 5) << Utils::pad("Date", 12) << Utils::pad("Time", 7)
       << Utils::pad("Patient", 22) << Utils::pad("Doctor", 22) << Utils::pad("Status", 12) << "Notes\n";
    os << "  " << string(95, '-') << "\n";
    for (const auto& a : list) {
        os << "  " << Utils::pad(to_string(a.id()), 5) << Utils::pad(a.date(), 12)
           << Utils::pad(a.time(), 7) << Utils::pad(patientName(patients, a.patientId()), 22)
           << Utils::pad(doctorName(doctors, a.doctorId()), 22)
           << Utils::pad(statusToString(a.status()), 12) << Utils::pad(a.notes(), 24) << "\n";
    }
    os << "  Total: " << list.size() << " appointment(s)\n";
    return os.str();
}

string ReportGenerator::dailyScheduleReport(const string& date, const vector<Appointment>& list,
                                                 const DoctorManager& doctors, const PatientManager& patients) {
    ostringstream os;
    os << "DAILY VISIT SCHEDULE - " << Utils::dayName(Utils::dayOfWeek(date)) << " " << date << "\n";
    os << string(60, '=') << "\n";

    int printed = 0;
    for (const auto& d : doctors.all()) {
        vector<const Appointment*> mine;
        for (const auto& a : list)
            if (a.doctorId() == d.id() && a.date() == date) mine.push_back(&a);
        if (mine.empty()) continue;

        os << "\nDr. " << d.name() << " (" << d.specialty() << ")\n";
        os << "  " << Utils::pad("Time", 8) << Utils::pad("Patient", 24) << Utils::pad("Phone", 16) << "Status\n";
        os << "  " << string(58, '-') << "\n";
        for (const Appointment* a : mine) {
            const Patient* p = patients.findById(a->patientId());
            os << "  " << Utils::pad(a->time(), 8) << Utils::pad(p ? p->name() : "(unknown)", 24)
               << Utils::pad(p ? p->phone() : "-", 16) << statusToString(a->status()) << "\n";
            ++printed;
        }
    }
    if (printed == 0) os << "\n  No appointments scheduled for this date.\n";
    else os << "\nTotal appointments: " << printed << "\n";
    return os.str();
}

string ReportGenerator::doctorSummaryReport(const vector<AppointmentManager::DoctorStats>& stats,
                                                 const DoctorManager& doctors) {
    ostringstream os;
    os << "APPOINTMENTS PER DOCTOR - CANCELLATION & NO-SHOW SUMMARY\n";
    os << string(88, '=') << "\n";
    os << Utils::pad("Doctor", 24) << Utils::pad("Total", 7) << Utils::pad("Booked", 8)
       << Utils::pad("Checked", 9) << Utils::pad("Done", 6) << Utils::pad("Cancel", 8)
       << Utils::pad("NoShow", 8) << Utils::pad("Cancel %", 10) << "NoShow %\n";
    os << string(88, '-') << "\n";

    AppointmentManager::DoctorStats sum;
    for (const auto& s : stats) {
        double cancelPct = s.total ? 100.0 * s.cancelled / s.total : 0.0;
        double noShowPct = s.total ? 100.0 * s.noShow / s.total : 0.0;
        char pct1[16], pct2[16];
        snprintf(pct1, sizeof(pct1), "%.1f%%", cancelPct);
        snprintf(pct2, sizeof(pct2), "%.1f%%", noShowPct);
        os << Utils::pad(doctorName(doctors, s.doctorId), 24) << Utils::pad(to_string(s.total), 7)
           << Utils::pad(to_string(s.booked), 8) << Utils::pad(to_string(s.checkedIn), 9)
           << Utils::pad(to_string(s.completed), 6) << Utils::pad(to_string(s.cancelled), 8)
           << Utils::pad(to_string(s.noShow), 8) << Utils::pad(pct1, 10) << pct2 << "\n";
        sum.total += s.total; sum.booked += s.booked; sum.checkedIn += s.checkedIn;
        sum.completed += s.completed; sum.cancelled += s.cancelled; sum.noShow += s.noShow;
    }
    os << string(88, '-') << "\n";
    os << Utils::pad("ALL DOCTORS", 24) << Utils::pad(to_string(sum.total), 7)
       << Utils::pad(to_string(sum.booked), 8) << Utils::pad(to_string(sum.checkedIn), 9)
       << Utils::pad(to_string(sum.completed), 6) << Utils::pad(to_string(sum.cancelled), 8)
       << Utils::pad(to_string(sum.noShow), 8) << "\n";
    return os.str();
}

bool ReportGenerator::saveReport(const string& fileName, const string& content,
                                 string& savedPath, string& err) {
    if (!Utils::ensureDirectory("reports")) {
        err = "Could not create the reports directory.";
        return false;
    }
    string path = "reports/" + fileName;
    ofstream out(path, ios::trunc);
    if (!out) { err = "Could not create " + path; return false; }
    out << content;
    out.flush();
    if (!out) { err = "Could not write " + path; return false; }
    savedPath = path;
    return true;
}


