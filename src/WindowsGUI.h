#ifndef WINDOWS_GUI_H
#define WINDOWS_GUI_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include "AppointmentManager.h"
#include "DoctorManager.h"
#include "PatientManager.h"
#include "ReportGenerator.h"
#include "UserManager.h"

#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

class WindowsGUI {
public:
    WindowsGUI(HINSTANCE instance, UserManager& users, PatientManager& patients,
               DoctorManager& doctors, AppointmentManager& appointments);
    int run(int showCommand);

private:
    struct StaticStyle {
        COLORREF textColor;
        COLORREF backgroundColor;
        HBRUSH brush;
        bool transparent;
    };

    enum class Screen {
        LOGIN, HOME, REGISTER_PATIENT, SEARCH_PATIENTS, PATIENT_HISTORY,
        BOOK_APPOINTMENT, RESCHEDULE, APPOINTMENT_STATUS, DAILY_REPORT,
        DOCTORS, DOCTOR_SCHEDULE_ADMIN, ACCOUNTS, DOCTOR_SCHEDULE,
        COMPLETE_VISIT, VISIT_NOTE, CHANGE_PASSWORD
    };

    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);
    void clearControls();
    void showLogin();
    void showHome();
    void showScreen(Screen screen);
    void createNavigation();
    HWND label(const string& text, int x, int y, int width = 340, bool lightText = false);
    void pageTitle(const string& text, int x, int y, int width = 500);
    HWND edit(const string& key, const string& caption, int x, int y,
              int width = 360, bool password = false);
    HWND button(const string& text, int id, int x, int y, int width = 170, bool primary = true);
    HWND outputBox(int x, int y, int width = 650, int height = 300);
    void setOutput(const string& text);
    string text(const string& key) const;
    bool integer(const string& key, int& value) const;
    void message(const string& text, bool error = false) const;
    void onCommand(int id);
    void togglePassword(int buttonId);
    void login();
    void loadSlots(bool rescheduling);
    void bookSelectedSlot();
    void rescheduleSelectedSlot();
    void generateDailyReport();
    void listDoctors();
    void listUsers();
    void doctorSchedule();
    void completeVisit();
    void saveVisitNote();
    void changePassword();
    static bool parseDays(const string& value, array<bool, 7>& days);

    HINSTANCE instance_;
    HWND window_;
    HFONT font_;
    HFONT labelFont_;
    HFONT headingFont_;
    HFONT outputFont_;
    HBRUSH backgroundBrush_;
    HBRUSH inputBrush_;
    HWND slotList_;
    HWND output_;
    vector<HWND> controls_;
    unordered_map<string, HWND> fields_;
    unordered_map<HWND, StaticStyle> staticStyles_;
    unordered_map<int, HWND> passwordFieldsByToggle_;
    unordered_map<int, HWND> passwordButtonsByToggle_;
    unordered_map<int, bool> passwordVisibility_;
    int nextPasswordToggleId_;
    Screen screen_;
    bool mustChangePassword_;
    User session_;
    UserManager& users_;
    PatientManager& patients_;
    DoctorManager& doctors_;
    AppointmentManager& appointments_;
};

#endif

