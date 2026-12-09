// Appointment.h - one booking: patient + doctor + date/time slot + lifecycle status
#ifndef APPOINTMENT_H
#define APPOINTMENT_H

#include <string>
using namespace std;

enum class AppointmentStatus { BOOKED, CHECKED_IN, COMPLETED, CANCELLED, NO_SHOW };

string statusToString(AppointmentStatus s);
bool statusFromString(const string& s, AppointmentStatus& out);

// FR-15: the ONLY allowed transitions are
//   Booked -> Checked in, Checked in -> Completed, Booked -> Cancelled, Booked -> No show
bool isValidTransition(AppointmentStatus from, AppointmentStatus to);

class Appointment {
public:
    Appointment();
    Appointment(int id, int patientId, int doctorId, const string& date,
                const string& time, AppointmentStatus status, const string& notes);

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const string& date() const { return date_; }
    const string& time() const { return time_; }
    AppointmentStatus status() const { return status_; }
    const string& notes() const { return notes_; }

    void setSlot(const string& date, const string& time) { date_ = date; time_ = time; }
    void setStatus(AppointmentStatus s) { status_ = s; }
    void setNotes(const string& n) { notes_ = n; }

    // A slot is blocked by every appointment except a cancelled one.
    bool occupiesSlot() const { return status_ != AppointmentStatus::CANCELLED; }

    static string csvHeader();
    string toCSV() const;
    static bool fromCSV(const string& line, Appointment& out);

private:
    int id_;
    int patientId_;
    int doctorId_;
    string date_;
    string time_;
    AppointmentStatus status_;
    string notes_;
};

#endif

