// ReportGenerator.h - builds printable text reports (FR-17, FR-18). Returns strings so the same
// output can be shown on the console, saved to a file, or later placed in a GUI text view.
#ifndef REPORTGENERATOR_H
#define REPORTGENERATOR_H

#include "AppointmentManager.h"
#include "DoctorManager.h"
#include "PatientManager.h"

#include <string>
#include <vector>
using namespace std;

class ReportGenerator {
public:
    static string appointmentTable(const vector<Appointment>& list,
                                        const DoctorManager& doctors, const PatientManager& patients);

    static string dailyScheduleReport(const string& date, const vector<Appointment>& list,
                                           const DoctorManager& doctors, const PatientManager& patients);

    static string doctorSummaryReport(const vector<AppointmentManager::DoctorStats>& stats,
                                           const DoctorManager& doctors);

    // Saves into the reports/ folder. Returns the path in 'savedPath' on success.
    static bool saveReport(const string& fileName, const string& content,
                           string& savedPath, string& err);
};

#endif

