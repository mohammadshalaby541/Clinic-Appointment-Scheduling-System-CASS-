// AppointmentManager.h - booking, conflict detection, rescheduling, status tracking, queries
// (FR-9 .. FR-18). Contains the core scheduling rules of CASS.
#ifndef APPOINTMENTMANAGER_H
#define APPOINTMENTMANAGER_H

#include "Appointment.h"
#include "DoctorManager.h"
#include "PatientManager.h"
#include "User.h"

#include <string>
#include <vector>
using namespace std;

// Used by report/filter screens. Empty / zero / false = "any".
struct AppointmentFilter {
    string date;
    int doctorId = 0;
    bool hasStatus = false;
    AppointmentStatus status = AppointmentStatus::BOOKED;
};

class AppointmentManager {
public:
    struct DoctorStats {
        int doctorId = 0;
        int total = 0, booked = 0, checkedIn = 0, completed = 0, cancelled = 0, noShow = 0;
    };

    AppointmentManager(const string& file, const DoctorManager& doctors, const PatientManager& patients);

    int load();          // returns number of malformed rows skipped
    bool save() const;

    // FR-9: free slots (not taken, not in the past) for a doctor on a date
    vector<string> availableSlots(int doctorId, const string& date) const;

    // FR-10 / FR-11: returns new appointment ID, or 0 + err
    int book(int patientId, int doctorId, const string& date, const string& time, string& err);
    // FR-13: only Booked appointments can be moved
    bool reschedule(int appointmentId, const string& newDate, const string& newTime, string& err);
    // FR-12, FR-14, FR-15. actorDoctorId is the acting doctor's profile ID (0 for non-doctors).
    bool changeStatus(int appointmentId, AppointmentStatus to, Role actor, int actorDoctorId, string& err);
    // FR-16: short visit note; only the appointment's own doctor, once checked in / completed
    bool addNote(int appointmentId, const string& note, int actorDoctorId, string& err);

    const Appointment* findById(int id) const;
    vector<Appointment> history(int patientId) const;                                   // FR-6
    vector<Appointment> forDoctorOnDate(int doctorId, const string& date) const;   // FR-16 daily
    vector<Appointment> filter(const AppointmentFilter& f) const;                       // FR-17
    vector<DoctorStats> statsPerDoctor() const;                                         // FR-18
    int countActive(int doctorId, const string& date) const;   // non-cancelled appointments that day

    const vector<Appointment>& all() const { return appointments_; }

private:
    bool slotTaken(int doctorId, const string& date, const string& time, int ignoreId) const;
    bool validateSlot(int doctorId, const string& date, const string& time,
                      int ignoreId, string& err) const;
    Appointment* findMutable(int id);
    static void sortChronologically(vector<Appointment>& v);

    vector<Appointment> appointments_;
    string file_;
    int nextId_;
    const DoctorManager& doctors_;
    const PatientManager& patients_;
};

#endif

