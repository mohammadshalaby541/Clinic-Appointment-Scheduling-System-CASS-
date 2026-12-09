// ConsoleUI.h - text-menu front end. It contains NO business rules: every decision is delegated to the
// manager classes, so a GUI can later replace this class without touching the logic.
#ifndef CONSOLEUI_H
#define CONSOLEUI_H

#include "AppointmentManager.h"
#include "DoctorManager.h"
#include "PatientManager.h"
#include "User.h"
#include "UserManager.h"

#include <string>
#include <vector>
using namespace std;

class ConsoleUI {
public:
    ConsoleUI(UserManager& users, PatientManager& patients, DoctorManager& doctors,
              AppointmentManager& appointments);

    void run();   // main loop: login -> role menu -> logout

private:
    // ---- session ----
    bool login();
    void changePasswordFlow();

    // ---- role menus ----
    void adminMenu();
    void receptionistMenu();
    void doctorMenu();

    // ---- admin ----
    void manageUsersMenu();
    void listUsers() const;
    void addUserFlow();
    void editUserFlow();
    void toggleUserFlow();
    void manageDoctorsMenu();
    void listDoctors() const;
    void addDoctorFlow();
    void editDoctorFlow();
    void setScheduleFlow();
    void addOffDayFlow();
    void removeOffDayFlow();
    void viewDoctorScheduleFlow();

    // ---- reports (admin + receptionist) ----
    void reportsMenu();
    void dailyReportFlow();
    void filterFlow();
    void summaryFlow();
    void offerSave(const string& fileName, const string& content);

    // ---- receptionist ----
    void registerPatientFlow();
    void searchPatientFlow();
    void editPatientFlow(int patientId);
    void patientHistoryFlow();
    void availableSlotsFlow();
    void bookAppointmentFlow();
    void rescheduleFlow();
    void statusChangeFlow(AppointmentStatus target);   // cancel / check-in / no-show

    // ---- doctor ----
    void doctorScheduleFlow(const string& date);
    void doctorWeeklyFlow();
    void completeVisitFlow();
    void addNoteFlow();

    // ---- shared helpers ----
    int selectPatient();                                        // 0 = cancelled
    int selectDoctor();                                         // 0 = cancelled
    int chooseAppointmentOf(int patientId, const vector<AppointmentStatus>& allowed);  // 0 = none
    string pickSlot(int doctorId, const string& date);                          // "" = none
    void printPatients(const vector<Patient>& list) const;
    void showError(const string& msg) const;
    static void header(const string& title);

    UserManager& users_;
    PatientManager& patients_;
    DoctorManager& doctors_;
    AppointmentManager& appts_;
    User session_;
};

#endif

