#include "AppointmentManager.h"
#include "Utils.h"

#include <algorithm>
using namespace std;

AppointmentManager::AppointmentManager(const string& file, const DoctorManager& doctors,
                                       const PatientManager& patients)
    : file_(file), nextId_(1), doctors_(doctors), patients_(patients) {}

int AppointmentManager::load() {
    appointments_.clear();
    nextId_ = 1;
    vector<string> lines;
    if (!Utils::loadLines(file_, lines)) return 0;
    int skipped = 0;
    for (size_t i = 1; i < lines.size(); ++i) {
        Appointment a;
        if (Appointment::fromCSV(lines[i], a)) {
            appointments_.push_back(a);
            nextId_ = max(nextId_, a.id() + 1);
        } else ++skipped;
    }
    return skipped;
}

bool AppointmentManager::save() const {
    vector<string> lines{Appointment::csvHeader()};
    for (const auto& a : appointments_) lines.push_back(a.toCSV());
    return Utils::saveLines(file_, lines);
}

Appointment* AppointmentManager::findMutable(int id) {
    for (auto& a : appointments_) if (a.id() == id) return &a;
    return nullptr;
}

const Appointment* AppointmentManager::findById(int id) const {
    for (const auto& a : appointments_) if (a.id() == id) return &a;
    return nullptr;
}

void AppointmentManager::sortChronologically(vector<Appointment>& v) {
    sort(v.begin(), v.end(), [](const Appointment& a, const Appointment& b) {
        if (a.date() != b.date()) return a.date() < b.date();
        if (a.time() != b.time()) return a.time() < b.time();
        return a.id() < b.id();
    });
}

// ---------------------------------------------------------------- slots

bool AppointmentManager::slotTaken(int doctorId, const string& date, const string& time, int ignoreId) const {
    for (const auto& a : appointments_)
        if (a.id() != ignoreId && a.doctorId() == doctorId && a.date() == date &&
            a.time() == time && a.occupiesSlot())
            return true;
    return false;
}

vector<string> AppointmentManager::availableSlots(int doctorId, const string& date) const {
    vector<string> free;
    const Doctor* d = doctors_.findById(doctorId);
    if (!d || !Utils::isValidDate(date)) return free;
    for (const auto& slot : d->generateSlots(date))
        if (!Utils::isInPast(date, slot) && !slotTaken(doctorId, date, slot, 0))
            free.push_back(slot);
    return free;
}

// Rechecks every slot constraint before either booking or rescheduling.
bool AppointmentManager::validateSlot(int doctorId, const string& date, const string& time,
                                      int ignoreId, string& err) const {
    const Doctor* d = doctors_.findById(doctorId);
    if (!d) { err = "Doctor not found."; return false; }
    if (!Utils::isValidDate(date)) { err = "Invalid date."; return false; }
    if (!Utils::isValidTime(time)) { err = "Invalid time."; return false; }
    if (Utils::isInPast(date, time)) { err = "Cannot book an appointment in the past."; return false; }
    if (!d->worksOnWeekday(Utils::dayOfWeek(date))) {
        err = "Dr. " + d->name() + " does not work on " + Utils::dayName(Utils::dayOfWeek(date)) + "s.";
        return false;
    }
    if (d->isOffDate(date)) { err = "Dr. " + d->name() + " is off on " + date + "."; return false; }
    auto slots = d->generateSlots(date);
    if (find(slots.begin(), slots.end(), time) == slots.end()) {
        err = "That time is not a valid slot (outside working hours or not on a slot boundary).";
        return false;
    }
    if (slotTaken(doctorId, date, time, ignoreId)) {
        err = "That slot is already booked.";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- booking

int AppointmentManager::book(int patientId, int doctorId, const string& date,
                             const string& time, string& err) {
    if (!patients_.findById(patientId)) { err = "Patient not found."; return 0; }
    if (!validateSlot(doctorId, date, time, 0, err)) return 0;

    appointments_.emplace_back(nextId_, patientId, doctorId, date, time, AppointmentStatus::BOOKED, "");
    if (!save()) {
        appointments_.pop_back();
        err = "Could not save data to disk.";
        return 0;
    }
    return nextId_++;
}

bool AppointmentManager::reschedule(int appointmentId, const string& newDate,
                                    const string& newTime, string& err) {
    Appointment* a = findMutable(appointmentId);
    if (!a) { err = "Appointment not found."; return false; }
    if (a->status() != AppointmentStatus::BOOKED) {
        err = "Only appointments with status 'Booked' can be rescheduled.";
        return false;
    }
    if (!validateSlot(a->doctorId(), newDate, newTime, a->id(), err)) return false;

    Appointment backup = *a;
    a->setSlot(newDate, newTime);   // the old slot is freed automatically
    if (!save()) { *a = backup; err = "Could not save data to disk."; return false; }
    return true;
}

// ---------------------------------------------------------------- status

bool AppointmentManager::changeStatus(int appointmentId, AppointmentStatus to, Role actor,
                                      int actorDoctorId, string& err) {
    Appointment* a = findMutable(appointmentId);
    if (!a) { err = "Appointment not found."; return false; }

    if (!isValidTransition(a->status(), to)) {
        err = "Invalid status change: " + statusToString(a->status()) + " -> " + statusToString(to) + ".";
        return false;
    }

    // Who may perform which change (FR-14)
    using S = AppointmentStatus;
    bool allowed = false;
    if (to == S::CHECKED_IN || to == S::NO_SHOW || to == S::CANCELLED) allowed = (actor == Role::RECEPTIONIST);
    else if (to == S::COMPLETED) allowed = (actor == Role::DOCTOR);
    if (!allowed) {
        err = "Your role is not permitted to set the status '" + statusToString(to) + "'.";
        return false;
    }
    if (to == S::NO_SHOW && !Utils::isInPast(a->date(), a->time())) {
        err = "An appointment can be marked no-show only after its scheduled time.";
        return false;
    }
    if (to == S::COMPLETED && a->doctorId() != actorDoctorId) {
        err = "You can only complete your own appointments.";
        return false;
    }

    S old = a->status();
    a->setStatus(to);   // Cancelled frees the slot automatically (see occupiesSlot)
    if (!save()) { a->setStatus(old); err = "Could not save data to disk."; return false; }
    return true;
}

bool AppointmentManager::addNote(int appointmentId, const string& noteIn, int actorDoctorId, string& err) {
    Appointment* a = findMutable(appointmentId);
    if (!a) { err = "Appointment not found."; return false; }
    if (a->doctorId() != actorDoctorId) { err = "You can only add notes to your own appointments."; return false; }
    if (a->status() != AppointmentStatus::CHECKED_IN && a->status() != AppointmentStatus::COMPLETED) {
        err = "Notes can only be added once the patient has checked in.";
        return false;
    }
    string note = Utils::trim(noteIn);
    if (note.size() > 200) { err = "Note is too long (max 200 characters)."; return false; }

    string old = a->notes();
    a->setNotes(note);
    if (!save()) { a->setNotes(old); err = "Could not save data to disk."; return false; }
    return true;
}

// ---------------------------------------------------------------- queries

vector<Appointment> AppointmentManager::history(int patientId) const {
    vector<Appointment> r;
    for (const auto& a : appointments_) if (a.patientId() == patientId) r.push_back(a);
    sortChronologically(r);
    return r;
}

vector<Appointment> AppointmentManager::forDoctorOnDate(int doctorId, const string& date) const {
    vector<Appointment> r;
    for (const auto& a : appointments_)
        if (a.doctorId() == doctorId && a.date() == date) r.push_back(a);
    sortChronologically(r);
    return r;
}

vector<Appointment> AppointmentManager::filter(const AppointmentFilter& f) const {
    vector<Appointment> r;
    for (const auto& a : appointments_) {
        if (!f.date.empty() && a.date() != f.date) continue;
        if (f.doctorId != 0 && a.doctorId() != f.doctorId) continue;
        if (f.hasStatus && a.status() != f.status) continue;
        r.push_back(a);
    }
    sortChronologically(r);
    return r;
}

vector<AppointmentManager::DoctorStats> AppointmentManager::statsPerDoctor() const {
    vector<DoctorStats> stats;
    for (const auto& d : doctors_.all()) {
        DoctorStats s;
        s.doctorId = d.id();
        for (const auto& a : appointments_) {
            if (a.doctorId() != d.id()) continue;
            ++s.total;
            switch (a.status()) {
                case AppointmentStatus::BOOKED: ++s.booked; break;
                case AppointmentStatus::CHECKED_IN: ++s.checkedIn; break;
                case AppointmentStatus::COMPLETED: ++s.completed; break;
                case AppointmentStatus::CANCELLED: ++s.cancelled; break;
                case AppointmentStatus::NO_SHOW: ++s.noShow; break;
            }
        }
        stats.push_back(s);
    }
    return stats;
}

int AppointmentManager::countActive(int doctorId, const string& date) const {
    int n = 0;
    for (const auto& a : appointments_)
        if (a.doctorId() == doctorId && a.date() == date && a.occupiesSlot()) ++n;
    return n;
}


