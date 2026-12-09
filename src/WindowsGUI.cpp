#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "WindowsGUI.h"
#include "Utils.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
using namespace std;

namespace {
enum {
    ID_LOGIN = 1000,
    NAV_DOCTORS = 1101, NAV_ADMIN_SCHEDULE = 1102, NAV_ACCOUNTS = 1103,
    NAV_ADMIN_REPORT = 1104, NAV_ADMIN_PASSWORD = 1105, NAV_ADMIN_LOGOUT = 1106,
    NAV_REGISTER = 1201, NAV_SEARCH = 1202, NAV_HISTORY = 1203, NAV_BOOK = 1204,
    NAV_RESCHEDULE = 1205, NAV_STATUS = 1206, NAV_RECEPTION_REPORT = 1207,
    NAV_RECEPTION_PASSWORD = 1208, NAV_RECEPTION_LOGOUT = 1209,
    NAV_DOCTOR_SCHEDULE = 1301, NAV_COMPLETE = 1302, NAV_NOTE = 1303,
    NAV_DOCTOR_PASSWORD = 1304, NAV_DOCTOR_LOGOUT = 1305,
    ACT_REGISTER = 2001, ACT_SEARCH, ACT_HISTORY, ACT_LOAD_SLOTS, ACT_BOOK,
    ACT_LOAD_RESCHEDULE_SLOTS, ACT_RESCHEDULE, ACT_CANCEL, ACT_CHECK_IN, ACT_NO_SHOW,
    ACT_DAILY_REPORT, ACT_ADD_DOCTOR, ACT_EDIT_DOCTOR, ACT_SAVE_SCHEDULE,
    ACT_ADD_OFF_DAY, ACT_REMOVE_OFF_DAY, ACT_ADD_USER, ACT_TOGGLE_USER,
    ACT_DOCTOR_SCHEDULE, ACT_COMPLETE_VISIT, ACT_SAVE_NOTE, ACT_CHANGE_PASSWORD
};

const char* WINDOW_CLASS = "CASSNativeWindow";
}

WindowsGUI::WindowsGUI(HINSTANCE instance, UserManager& users, PatientManager& patients,
                       DoctorManager& doctors, AppointmentManager& appointments)
    : instance_(instance), window_(nullptr), font_(nullptr), labelFont_(nullptr), headingFont_(nullptr),
      outputFont_(nullptr),
      backgroundBrush_(nullptr), inputBrush_(nullptr), slotList_(nullptr), output_(nullptr),
      nextPasswordToggleId_(3000),
      screen_(Screen::LOGIN), mustChangePassword_(false),
      users_(users), patients_(patients), doctors_(doctors), appointments_(appointments) {}

int WindowsGUI::run(int showCommand) {
    (void)showCommand; // The interface intentionally opens maximized.
    backgroundBrush_ = CreateSolidBrush(RGB(241, 246, 251));
    inputBrush_ = CreateSolidBrush(RGB(247, 250, 255));
    font_ = CreateFontA(-19, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                        DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    labelFont_ = CreateFontA(-19, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    headingFont_ = CreateFontA(-28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    outputFont_ = CreateFontA(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              FIXED_PITCH | FF_MODERN, "Consolas");

    WNDCLASSA wc{};
    wc.lpfnWndProc = WindowsGUI::windowProc;
    wc.hInstance = instance_;
    wc.lpszClassName = WINDOW_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = backgroundBrush_;
    if (!RegisterClassA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return 1;

    window_ = CreateWindowExA(0, WINDOW_CLASS, "CASS - Clinic Appointment Scheduling System",
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1040, 740,
                              nullptr, nullptr, instance_, this);
    if (!window_) return 1;

    // Start maximized so the workspace uses the available screen area.
    ShowWindow(window_, SW_MAXIMIZE);
    if (screen_ == Screen::LOGIN) showLogin();
    UpdateWindow(window_);
    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK WindowsGUI::windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    WindowsGUI* self = reinterpret_cast<WindowsGUI*>(GetWindowLongPtrA(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        CREATESTRUCTA* create = reinterpret_cast<CREATESTRUCTA*>(lParam);
        self = static_cast<WindowsGUI*>(create->lpCreateParams);
        self->window_ = window;
        SetWindowLongPtrA(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    return self ? self->handleMessage(message, wParam, lParam)
                : DefWindowProcA(window, message, wParam, lParam);
}

LRESULT WindowsGUI::handleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_CREATE) {
        showLogin();
        return 0;
    }
    if (message == WM_GETMINMAXINFO) {
        MINMAXINFO* limits = reinterpret_cast<MINMAXINFO*>(lParam);
        limits->ptMinTrackSize.x = 1040;
        limits->ptMinTrackSize.y = 740;
        return 0;
    }
    if (message == WM_CTLCOLORSTATIC) {
        HDC dc = reinterpret_cast<HDC>(wParam);
        HWND control = reinterpret_cast<HWND>(lParam);
        auto style = staticStyles_.find(control);
        if (style != staticStyles_.end()) {
            SetTextColor(dc, style->second.textColor);
            if (style->second.transparent) {
                SetBkMode(dc, TRANSPARENT);
            } else {
                SetBkMode(dc, OPAQUE);
                SetBkColor(dc, style->second.backgroundColor);
            }
            return reinterpret_cast<LRESULT>(style->second.brush);
        }
        
        if (control == output_) {
            SetTextColor(dc, RGB(26, 43, 62));
            SetBkMode(dc, OPAQUE);
            SetBkColor(dc, RGB(247, 250, 255));
            return reinterpret_cast<LRESULT>(inputBrush_);
        }
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(31, 48, 68));
        return reinterpret_cast<LRESULT>(backgroundBrush_);
    }
    if (message == WM_CTLCOLOREDIT) {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, RGB(26, 43, 62));
        SetBkColor(dc, RGB(247, 250, 255));
        return reinterpret_cast<LRESULT>(inputBrush_);
    }
    if (message == WM_CTLCOLORLISTBOX) {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, RGB(26, 43, 62));
        SetBkColor(dc, RGB(247, 250, 255));
        return reinterpret_cast<LRESULT>(inputBrush_);
    }
    if (message == WM_COMMAND && HIWORD(wParam) == BN_CLICKED) {
        onCommand(LOWORD(wParam));
        return 0;
    }
    if (message == WM_DESTROY) {
        if (font_) DeleteObject(font_);
        if (labelFont_) DeleteObject(labelFont_);
        if (headingFont_) DeleteObject(headingFont_);
        if (outputFont_) DeleteObject(outputFont_);
        if (backgroundBrush_) DeleteObject(backgroundBrush_);
        if (inputBrush_) DeleteObject(inputBrush_);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window_, message, wParam, lParam);
}

void WindowsGUI::clearControls() {
    for (HWND control : controls_) DestroyWindow(control);
    controls_.clear();
    fields_.clear();
    staticStyles_.clear();
    passwordFieldsByToggle_.clear();
    passwordButtonsByToggle_.clear();
    passwordVisibility_.clear();
    nextPasswordToggleId_ = 3000;
    slotList_ = nullptr;
    output_ = nullptr;
}

HWND WindowsGUI::label(const string& value, int x, int y, int width, bool lightText) {
    HWND control = CreateWindowExA(0, "STATIC", value.c_str(), WS_CHILD | WS_VISIBLE,
                                   x, y, width, 30, window_, nullptr, instance_, nullptr);
    if (labelFont_) SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(labelFont_), TRUE);
    controls_.push_back(control);
    (void)lightText;
    staticStyles_[control] = {RGB(31, 48, 68), RGB(241, 246, 251), backgroundBrush_, true};
    return control;
}

void WindowsGUI::pageTitle(const string& value, int x, int y, int width) {
    HWND control = CreateWindowExA(0, "STATIC", value.c_str(), WS_CHILD | WS_VISIBLE,
                                   x, y, width, 40, window_, nullptr, instance_, nullptr);
    if (headingFont_) SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(headingFont_), TRUE);
    controls_.push_back(control);
    staticStyles_[control] = {RGB(31, 48, 68), RGB(241, 246, 251), backgroundBrush_, true};
}

// Password inputs use the same label-and-field layout as the other forms.
HWND WindowsGUI::edit(const string& key, const string& caption, int x, int y,
                      int width, bool password) {
    label(caption, x, y, width);
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL;
    if (password) style |= ES_PASSWORD;
    const int toggleWidth = password ? 82 : 0;
    HWND control = CreateWindowExA(0, "EDIT", "", style,
                                   x, y + 31, width - toggleWidth, 34, window_, nullptr, instance_, nullptr);
    if (font_) SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
    controls_.push_back(control);
    fields_[key] = control;

    if (password) {
        const int toggleId = nextPasswordToggleId_++;
        HWND toggle = CreateWindowExA(0, "BUTTON", "Show",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                      x + width - toggleWidth, y + 31, toggleWidth, 34,
                                      window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(toggleId)),
                                      instance_, nullptr);
        if (font_) SendMessageA(toggle, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
        controls_.push_back(toggle);
        passwordFieldsByToggle_[toggleId] = control;
        passwordButtonsByToggle_[toggleId] = toggle;
        passwordVisibility_[toggleId] = false;
        InvalidateRect(toggle, nullptr, TRUE);
    }
    return control;
}

HWND WindowsGUI::button(const string& caption, int id, int x, int y, int width, bool primary) {
    (void)primary;
    HWND control = CreateWindowExA(0, "BUTTON", caption.c_str(),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                   x, y, width, 42, window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                   instance_, nullptr);
    if (font_) SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
    controls_.push_back(control);
    InvalidateRect(control, nullptr, TRUE);
    return control;
}

HWND WindowsGUI::outputBox(int x, int y, int width, int height) {
    HWND control = CreateWindowExA(0, "EDIT", "",
                                   WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_HSCROLL |
                                   ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_READONLY,
                                   x, y, width, height, window_, nullptr, instance_, nullptr);
    if (outputFont_) SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(outputFont_), TRUE);
    controls_.push_back(control);
    output_ = control;
    return control;
}

string WindowsGUI::text(const string& key) const {
    auto it = fields_.find(key);
    if (it == fields_.end()) return "";
    int length = GetWindowTextLengthA(it->second);
    string value(static_cast<size_t>(length) + 1, '\0');
    GetWindowTextA(it->second, &value[0], length + 1);
    value.resize(static_cast<size_t>(length));
    return value;
}

bool WindowsGUI::integer(const string& key, int& value) const {
    return Utils::toInt(Utils::trim(text(key)), value);
}

void WindowsGUI::setOutput(const string& value) {
    if (!output_) return;

    // Normalize LF-only report text for the Windows multiline edit control.
    string windowsText;
    windowsText.reserve(value.size());
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '\n' && (i == 0 || value[i - 1] != '\r')) windowsText += '\r';
        windowsText += value[i];
    }

    // Clear and redraw the multiline control so changed statuses cannot leave old text behind.
    SendMessageA(output_, WM_SETREDRAW, FALSE, 0);
    SetWindowTextA(output_, "");
    SetWindowTextA(output_, windowsText.c_str());
    SendMessageA(output_, EM_SETSEL, 0, 0);
    SendMessageA(output_, EM_SCROLLCARET, 0, 0);
    SendMessageA(output_, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(output_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}

void WindowsGUI::message(const string& value, bool error) const {
    MessageBoxA(window_, value.c_str(), error ? "CASS - Error" : "CASS",
                MB_OK | (error ? MB_ICONERROR : MB_ICONINFORMATION));
}

void WindowsGUI::createNavigation() {
    if (screen_ == Screen::CHANGE_PASSWORD && mustChangePassword_) {
        label("CASS", 20, 17, 180, true);
        label("Password update required before continuing", 250, 17, 650, true);
        return;
    }
    label("CASS", 20, 17, 180, true);
    label(session_.fullName() + "  |  " + roleToString(session_.role()), 250, 17, 520, true);
    button("Change password", NAV_ADMIN_PASSWORD, 790, 10, 200, screen_ == Screen::CHANGE_PASSWORD);
    int y = 79;
    const int x = 5;
    const int width = 220;
    if (session_.role() == Role::RECEPTIONIST) {
        button("Register patient", NAV_REGISTER, x, y, width, screen_ == Screen::REGISTER_PATIENT); y += 47;
        button("Search patients", NAV_SEARCH, x, y, width, screen_ == Screen::SEARCH_PATIENTS); y += 47;
        button("Appointment history", NAV_HISTORY, x, y, width, screen_ == Screen::PATIENT_HISTORY); y += 47;
        button("Book appointment", NAV_BOOK, x, y, width, screen_ == Screen::BOOK_APPOINTMENT); y += 47;
        button("Reschedule", NAV_RESCHEDULE, x, y, width, screen_ == Screen::RESCHEDULE); y += 47;
        button("Appointment status", NAV_STATUS, x, y, width, screen_ == Screen::APPOINTMENT_STATUS); y += 47;
        button("Daily report", NAV_RECEPTION_REPORT, x, y, width, screen_ == Screen::DAILY_REPORT); y += 47;
        button("Log out", NAV_RECEPTION_LOGOUT, x, y, width, false);
    } else if (session_.role() == Role::ADMIN) {
        button("Doctors", NAV_DOCTORS, x, y, width, screen_ == Screen::DOCTORS); y += 47;
        button("Doctor schedules", NAV_ADMIN_SCHEDULE, x, y, width, screen_ == Screen::DOCTOR_SCHEDULE_ADMIN); y += 47;
        button("User accounts", NAV_ACCOUNTS, x, y, width, screen_ == Screen::ACCOUNTS); y += 47;
        button("Daily report", NAV_ADMIN_REPORT, x, y, width, screen_ == Screen::DAILY_REPORT); y += 47;
        button("Log out", NAV_ADMIN_LOGOUT, x, y, width, false);
    } else {
        button("My schedule", NAV_DOCTOR_SCHEDULE, x, y, width, screen_ == Screen::DOCTOR_SCHEDULE); y += 47;
        button("Complete visit", NAV_COMPLETE, x, y, width, screen_ == Screen::COMPLETE_VISIT); y += 47;
        button("Visit note", NAV_NOTE, x, y, width, screen_ == Screen::VISIT_NOTE); y += 47;
        button("Log out", NAV_DOCTOR_LOGOUT, x, y, width, false);
    }
}

void WindowsGUI::showLogin() {
    clearControls();
    screen_ = Screen::LOGIN;
    RECT client{};
    GetClientRect(window_, &client);
    const int cardX = max(20L, (client.right - 624) / 2);
    const int cardY = max(20L, (client.bottom - 590) / 2);
    pageTitle("Clinic Appointment Scheduling System", cardX + 32, cardY + 45, 560);
    label("Sign in with your clinic account", cardX + 82, cardY + 95, 460);
    edit("username", "Username", cardX + 82, cardY + 145, 460);
    edit("password", "Password", cardX + 82, cardY + 235, 460, true);
    button("Sign in", ID_LOGIN, cardX + 82, cardY + 330, 170);
    label("CASS desktop application", cardX + 82, cardY + 400, 460);
    SetFocus(fields_["username"]);
}

void WindowsGUI::showHome() {
    clearControls();
    screen_ = Screen::HOME;
    createNavigation();
    pageTitle("Welcome, " + session_.fullName(), 250, 120, 700);
    label("Choose a task from the navigation panel.", 250, 172, 700);
    if (session_.role() == Role::ADMIN)
        label("Start by adding doctor profiles, setting schedules, and creating staff accounts.", 250, 220, 700);
    else if (session_.role() == Role::RECEPTIONIST)
        label("Register patients and manage their appointments.", 250, 220, 700);
    else
        label("View your schedule and record completed visits.", 250, 220, 700);
}

void WindowsGUI::showScreen(Screen screen) {
    clearControls();
    screen_ = screen;
    createNavigation();
    const int x = 250;
    int y = 105;
    switch (screen) {
    case Screen::REGISTER_PATIENT:
        pageTitle("Register a patient", x, y, 500); y += 42;
        edit("patient-name", "Full name", x, y); y += 70;
        edit("patient-age", "Age", x, y, 220); y += 70;
        edit("patient-gender", "Gender (Male, Female, or Other)", x, y, 360); y += 70;
        edit("patient-phone", "Phone", x, y, 360); y += 70;
        edit("patient-address", "Address", x, y, 560); y += 70;
        button("Register patient", ACT_REGISTER, x, y, 180);
        break;
    case Screen::SEARCH_PATIENTS:
        pageTitle("Search patients", x, y, 500); y += 42;
        edit("patient-query", "Search by name, ID, or phone", x, y, 420);
        button("Search", ACT_SEARCH, 690, y + 31, 120);
        outputBox(x, y + 82, 700, 380);
        break;
    case Screen::PATIENT_HISTORY:
        pageTitle("Patient appointment history", x, y, 500); y += 42;
        edit("history-patient-id", "Patient ID", x, y, 220);
        button("Show history", ACT_HISTORY, 500, y + 31, 160);
        outputBox(x, y + 85, 700, 380);
        break;
    case Screen::BOOK_APPOINTMENT:
        pageTitle("Book an appointment", x, y, 500); y += 42;
        edit("book-patient-id", "Patient ID", x, y, 250); y += 70;
        edit("book-doctor-id", "Doctor ID", x, y, 250); y += 70;
        edit("book-date", "Date (YYYY-MM-DD)", x, y, 250); y += 70;
        button("Find available slots", ACT_LOAD_SLOTS, x, y, 200);
        slotList_ = CreateWindowExA(0, "LISTBOX", "",
                                    WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | WS_TABSTOP,
                                    x, y + 50, 300, 240, window_, nullptr, instance_, nullptr);
        if (font_) SendMessageA(slotList_, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
        controls_.push_back(slotList_);
        button("Book selected slot", ACT_BOOK, x + 330, y + 50, 210);
        break;
    case Screen::RESCHEDULE:
        pageTitle("Reschedule a booked appointment", x, y, 550); y += 42;
        edit("reschedule-id", "Appointment ID", x, y, 250); y += 70;
        edit("reschedule-date", "New date (YYYY-MM-DD)", x, y, 250); y += 70;
        button("Find available slots", ACT_LOAD_RESCHEDULE_SLOTS, x, y, 200);
        slotList_ = CreateWindowExA(0, "LISTBOX", "",
                                    WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | WS_TABSTOP,
                                    x, y + 50, 300, 240, window_, nullptr, instance_, nullptr);
        if (font_) SendMessageA(slotList_, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
        controls_.push_back(slotList_);
        button("Move appointment", ACT_RESCHEDULE, x + 330, y + 50, 205);
        break;
    case Screen::APPOINTMENT_STATUS:
        pageTitle("Update appointment status", x, y, 500); y += 42;
        edit("status-id", "Appointment ID", x, y, 250); y += 80;
        button("Cancel", ACT_CANCEL, x, y, 130);
        button("Check in", ACT_CHECK_IN, x + 145, y, 130);
        button("Mark no-show", ACT_NO_SHOW, x + 290, y, 160);
        break;
    case Screen::DAILY_REPORT:
        pageTitle("Daily appointment report", x, y, 500); y += 42;
        edit("report-date", "Date (YYYY-MM-DD; blank = today)", x, y, 360);
        button("Generate report", ACT_DAILY_REPORT, x + 410, y + 31, 180);
        outputBox(x, y + 85, 700, 400);
        break;
    case Screen::DOCTORS:
        pageTitle("Doctor profiles", x, y, 500); y += 42;
        edit("doctor-id", "Doctor ID (for editing; leave blank to add)", x, y, 440); y += 70;
        edit("doctor-name", "Doctor name", x, y, 360); y += 70;
        edit("doctor-specialty", "Specialty", x, y, 360); y += 70;
        button("Add doctor", ACT_ADD_DOCTOR, x, y, 150);
        button("Save profile changes", ACT_EDIT_DOCTOR, x + 170, y, 230);
        outputBox(x, y + 55, 700, 250);
        listDoctors();
        break;
    case Screen::DOCTOR_SCHEDULE_ADMIN:
        pageTitle("Set a doctor's weekly schedule", x, y, 600); y += 42;
        edit("schedule-doctor-id", "Doctor ID", x, y, 220); y += 70;
        edit("schedule-days", "Working days: 0=Sun ... 6=Sat (e.g. 1 2 3 4 5)", x, y, 520); y += 70;
        edit("schedule-start", "Start time (HH:MM)", x, y, 220); y += 70;
        edit("schedule-end", "End time (HH:MM)", x, y, 220); y += 70;
        edit("schedule-slot", "Slot minutes (5-120)", x, y, 260); y += 70;
        button("Save schedule", ACT_SAVE_SCHEDULE, x, y, 170);
        edit("off-date", "Off day (YYYY-MM-DD)", x + 285, y - 70, 260);
        button("Add off day", ACT_ADD_OFF_DAY, x + 285, y, 140);
        button("Remove off day", ACT_REMOVE_OFF_DAY, x + 435, y, 175);
        break;
    case Screen::ACCOUNTS:
        pageTitle("Staff accounts", x, y, 500); y += 42;
        edit("account-username", "Username", x, y, 260); y += 70;
        edit("account-password", "Password (minimum 6 characters)", x, y, 340, true); y += 70;
        edit("account-name", "Full name", x, y, 360); y += 70;
        edit("account-role", "Role: admin, receptionist, or doctor", x, y, 380); y += 70;
        edit("account-doctor-id", "Doctor profile ID (0 for non-doctor accounts)", x, y, 460); y += 70;
        button("Add account", ACT_ADD_USER, x, y, 150);
        edit("toggle-user-id", "User ID to activate/deactivate", x + 410, 147, 300);
        button("Toggle account", ACT_TOGGLE_USER, x + 410, 222, 180);
        label("Use the User ID to change account status.", x + 410, 274, 320);
        outputBox(x, y + 55, 700, 120);
        listUsers();
        break;
    case Screen::DOCTOR_SCHEDULE:
        pageTitle("My schedule", x, y, 500); y += 42;
        edit("doctor-date", "Date (YYYY-MM-DD; blank = today)", x, y, 360);
        button("Load schedule", ACT_DOCTOR_SCHEDULE, x + 410, y + 31, 160);
        outputBox(x, y + 85, 700, 400);
        break;
    case Screen::COMPLETE_VISIT:
        pageTitle("Complete a checked-in visit", x, y, 500); y += 42;
        edit("complete-id", "Appointment ID", x, y, 240); y += 70;
        edit("complete-note", "Short visit note (optional, max 200 characters)", x, y, 500); y += 70;
        button("Complete visit", ACT_COMPLETE_VISIT, x, y, 170);
        break;
    case Screen::VISIT_NOTE:
        pageTitle("Add or update a visit note", x, y, 500); y += 42;
        edit("note-id", "Appointment ID", x, y, 240); y += 70;
        edit("visit-note", "Visit note (max 200 characters)", x, y, 500); y += 70;
        button("Save note", ACT_SAVE_NOTE, x, y, 150);
        break;
    case Screen::CHANGE_PASSWORD:
        pageTitle("Change password", x, y, 500); y += 42;
        edit("old-password", "Current password", x, y, 380, true); y += 70;
        edit("new-password", "New password (minimum 6 characters)", x, y, 380, true); y += 70;
        edit("repeat-password", "Repeat new password", x, y, 380, true); y += 70;
        button("Update password", ACT_CHANGE_PASSWORD, x, y, 190);
        break;
    default:
        break;
    }
}




bool WindowsGUI::parseDays(const string& value, array<bool, 7>& days) {
    string normalized = value;
    replace(normalized.begin(), normalized.end(), ',', ' ');
    istringstream input(normalized);
    string token;
    days.fill(false);
    bool any = false;
    while (input >> token) {
        int day = -1;
        if (!Utils::toInt(token, day) || day < 0 || day > 6) return false;
        days[static_cast<size_t>(day)] = true;
        any = true;
    }
    return any;
}

void WindowsGUI::togglePassword(int buttonId) {
    auto field = passwordFieldsByToggle_.find(buttonId);
    auto button = passwordButtonsByToggle_.find(buttonId);
    auto visible = passwordVisibility_.find(buttonId);
    if (field == passwordFieldsByToggle_.end() || button == passwordButtonsByToggle_.end() ||
        visible == passwordVisibility_.end()) return;

    visible->second = !visible->second;
    SendMessageA(field->second, EM_SETPASSWORDCHAR, visible->second ? 0 : '*', 0);
    InvalidateRect(field->second, nullptr, TRUE);
    UpdateWindow(field->second);
    const string caption = visible->second ? "Hide" : "Show";
    SetWindowTextA(button->second, caption.c_str());
    InvalidateRect(button->second, nullptr, TRUE);
}

void WindowsGUI::login() {
    string error;
    const string username = text("username");
    const string password = text("password");
    const User* user = users_.authenticate(username, password, error);
    if (!user) {
        message(error, true);
        return;
    }
    session_ = *user;
    mustChangePassword_ = session_.username() == "admin" && password == "admin123";
    if (mustChangePassword_) {
        message("This is the default administrator password. Change it before continuing.");
        showScreen(Screen::CHANGE_PASSWORD);
    } else {
        showHome();
    }
}

void WindowsGUI::loadSlots(bool rescheduling) {
    int patientId = 0;
    int doctorId = 0;
    string date;
    int appointmentId = 0;
    if (rescheduling) {
        if (!integer("reschedule-id", appointmentId)) { message("Enter a valid appointment ID.", true); return; }
        const Appointment* appointment = appointments_.findById(appointmentId);
        if (!appointment) { message("Appointment not found.", true); return; }
        if (appointment->status() != AppointmentStatus::BOOKED) {
            message("Only booked appointments can be rescheduled.", true);
            return;
        }
        doctorId = appointment->doctorId();
        date = Utils::trim(text("reschedule-date"));
    } else {
        if (!integer("book-patient-id", patientId) || !patients_.findById(patientId)) {
            message("Enter a valid patient ID.", true);
            return;
        }
        if (!integer("book-doctor-id", doctorId) || !doctors_.findById(doctorId)) {
            message("Enter a valid doctor ID.", true);
            return;
        }
        date = Utils::trim(text("book-date"));
    }
    if (!Utils::isValidDate(date)) { message("Enter a date in YYYY-MM-DD format.", true); return; }

    SendMessageA(slotList_, LB_RESETCONTENT, 0, 0);
    const vector<string> slots = appointments_.availableSlots(doctorId, date);
    for (const string& slot : slots)
        SendMessageA(slotList_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(slot.c_str()));
    if (slots.empty()) message("There are no available slots for that doctor and date.");
}

void WindowsGUI::bookSelectedSlot() {
    int patientId = 0, doctorId = 0;
    if (!integer("book-patient-id", patientId) || !integer("book-doctor-id", doctorId)) {
        message("Enter valid patient and doctor IDs.", true);
        return;
    }
    if (!slotList_ || SendMessageA(slotList_, LB_GETCURSEL, 0, 0) == LB_ERR) {
        message("Select an available time slot first.", true);
        return;
    }
    int index = static_cast<int>(SendMessageA(slotList_, LB_GETCURSEL, 0, 0));
    char selected[16]{};
    SendMessageA(slotList_, LB_GETTEXT, index, reinterpret_cast<LPARAM>(selected));
    string error;
    int id = appointments_.book(patientId, doctorId, Utils::trim(text("book-date")), selected, error);
    if (!id) message(error, true);
    else {
        message("Appointment booked successfully. Appointment ID: " + to_string(id));
        showScreen(Screen::BOOK_APPOINTMENT);
    }
}

void WindowsGUI::rescheduleSelectedSlot() {
    int appointmentId = 0;
    if (!integer("reschedule-id", appointmentId)) { message("Enter a valid appointment ID.", true); return; }
    if (!slotList_ || SendMessageA(slotList_, LB_GETCURSEL, 0, 0) == LB_ERR) {
        message("Select an available time slot first.", true);
        return;
    }
    int index = static_cast<int>(SendMessageA(slotList_, LB_GETCURSEL, 0, 0));
    char selected[16]{};
    SendMessageA(slotList_, LB_GETTEXT, index, reinterpret_cast<LPARAM>(selected));
    string error;
    if (!appointments_.reschedule(appointmentId, Utils::trim(text("reschedule-date")), selected, error))
        message(error, true);
    else {
        message("Appointment rescheduled. Its previous slot is available again.");
        showScreen(Screen::RESCHEDULE);
    }
}

void WindowsGUI::generateDailyReport() {
    string date = Utils::trim(text("report-date"));
    if (date.empty()) date = Utils::todayDate();
    if (!Utils::isValidDate(date)) { message("Enter a date in YYYY-MM-DD format.", true); return; }
    AppointmentFilter filter;
    filter.date = date;
    string report = ReportGenerator::dailyScheduleReport(date, appointments_.filter(filter), doctors_, patients_);
    setOutput(report);
}

void WindowsGUI::listDoctors() {
    if (!output_) return;
    ostringstream out;
    out << "ID     Doctor                  Specialty             Days                 Hours          Slot\r\n";
    out << "--------------------------------------------------------------------------\r\n";
    for (const Doctor& doctor : doctors_.all()) {
        out << left << setw(7) << doctor.id() << setw(24) << doctor.name().substr(0, 22)
            << setw(22) << doctor.specialty().substr(0, 20) << setw(21) << doctor.workDaysString()
            << doctor.startTime() << "-" << doctor.endTime() << "   " << doctor.slotMinutes() << " min\r\n";
    }
    setOutput(out.str());
}

void WindowsGUI::listUsers() {
    if (!output_) return;
    ostringstream out;
    out << "ID     Username             Name                      Role          Status\r\n";
    out << "--------------------------------------------------------------------------\r\n";
    for (const User& user : users_.all())
        out << left << setw(7) << user.id() << setw(21) << user.username().substr(0, 19)
            << setw(26) << user.fullName().substr(0, 24) << setw(14) << roleToString(user.role())
            << (user.isActive() ? "Active" : "Inactive") << "\r\n";
    setOutput(out.str());
}

void WindowsGUI::doctorSchedule() {
    string date = Utils::trim(text("doctor-date"));
    if (date.empty()) date = Utils::todayDate();
    if (!Utils::isValidDate(date)) { message("Enter a date in YYYY-MM-DD format.", true); return; }
    if (session_.doctorId() <= 0 || !doctors_.findById(session_.doctorId())) {
        message("Your account is not linked to a doctor profile.", true);
        return;
    }
    const Doctor* doctor = doctors_.findById(session_.doctorId());
    string result = "Dr. " + doctor->name() + " - " + Utils::dayName(Utils::dayOfWeek(date)) + " " + date + "\r\n";
    if (!doctor->isWorkingDate(date))
        result += doctor->isOffDate(date) ? "Off day\r\n\r\n" : "Not scheduled to work this weekday\r\n\r\n";
    result += ReportGenerator::appointmentTable(appointments_.forDoctorOnDate(session_.doctorId(), date), doctors_, patients_);
    setOutput(result);
}

void WindowsGUI::completeVisit() {
    int appointmentId = 0;
    if (!integer("complete-id", appointmentId)) { message("Enter a valid appointment ID.", true); return; }
    string error;
    if (!appointments_.changeStatus(appointmentId, AppointmentStatus::COMPLETED,
                                    Role::DOCTOR, session_.doctorId(), error)) {
        message(error, true);
        return;
    }
    string note = Utils::trim(text("complete-note"));
    if (!note.empty() && !appointments_.addNote(appointmentId, note, session_.doctorId(), error)) {
        message("Visit completed, but the note was not saved: " + error, true);
        return;
    }
    message("Visit marked completed.");
    showScreen(Screen::COMPLETE_VISIT);
}

void WindowsGUI::saveVisitNote() {
    int appointmentId = 0;
    if (!integer("note-id", appointmentId)) { message("Enter a valid appointment ID.", true); return; }
    string error;
    if (!appointments_.addNote(appointmentId, text("visit-note"), session_.doctorId(), error))
        message(error, true);
    else message("Visit note saved.");
}

void WindowsGUI::changePassword() {
    const string password = text("new-password");
    if (password != text("repeat-password")) { message("The new passwords do not match.", true); return; }
    string error;
    if (!users_.changeOwnPassword(session_.id(), text("old-password"), password, error)) {
        message(error, true);
        return;
    }
    const User* updated = users_.findById(session_.id());
    if (updated) session_ = *updated;
    mustChangePassword_ = false;
    message("Password changed successfully.");
    showHome();
}

void WindowsGUI::onCommand(int id) {
    if (passwordFieldsByToggle_.find(id) != passwordFieldsByToggle_.end()) {
        togglePassword(id);
        return;
    }
    if (id == ID_LOGIN) { login(); return; }
    switch (id) {
    case NAV_REGISTER: showScreen(Screen::REGISTER_PATIENT); return;
    case NAV_SEARCH: showScreen(Screen::SEARCH_PATIENTS); return;
    case NAV_HISTORY: showScreen(Screen::PATIENT_HISTORY); return;
    case NAV_BOOK: showScreen(Screen::BOOK_APPOINTMENT); return;
    case NAV_RESCHEDULE: showScreen(Screen::RESCHEDULE); return;
    case NAV_STATUS: showScreen(Screen::APPOINTMENT_STATUS); return;
    case NAV_RECEPTION_REPORT: case NAV_ADMIN_REPORT: showScreen(Screen::DAILY_REPORT); return;
    case NAV_DOCTORS: showScreen(Screen::DOCTORS); return;
    case NAV_ADMIN_SCHEDULE: showScreen(Screen::DOCTOR_SCHEDULE_ADMIN); return;
    case NAV_ACCOUNTS: showScreen(Screen::ACCOUNTS); return;
    case NAV_DOCTOR_SCHEDULE: showScreen(Screen::DOCTOR_SCHEDULE); return;
    case NAV_COMPLETE: showScreen(Screen::COMPLETE_VISIT); return;
    case NAV_NOTE: showScreen(Screen::VISIT_NOTE); return;
    case NAV_ADMIN_PASSWORD: case NAV_RECEPTION_PASSWORD: case NAV_DOCTOR_PASSWORD:
        showScreen(Screen::CHANGE_PASSWORD); return;
    case NAV_ADMIN_LOGOUT: case NAV_RECEPTION_LOGOUT: case NAV_DOCTOR_LOGOUT:
        session_ = User(); mustChangePassword_ = false; showLogin(); return;
    default: break;
    }

    string error;
    switch (id) {
    case ACT_REGISTER: {
        int age = 0;
        if (!integer("patient-age", age)) { message("Enter a valid age.", true); return; }
        int patientId = patients_.addPatient(text("patient-name"), age, text("patient-gender"),
                                             text("patient-phone"), text("patient-address"), error);
        if (!patientId) message(error, true);
        else { message("Patient registered. Patient ID: " + to_string(patientId)); showScreen(Screen::REGISTER_PATIENT); }
        return;
    }
    case ACT_SEARCH: {
        ostringstream result;
        result << "ID     Name                         Age   Gender     Phone\r\n";
        result << "---------------------------------------------------------------\r\n";
        const vector<Patient> matches = patients_.search(text("patient-query"));
        for (const Patient& patient : matches)
            result << left << setw(7) << patient.id() << setw(29) << patient.name().substr(0, 27)
                   << setw(6) << patient.age() << setw(11) << patient.gender() << patient.phone() << "\r\n";
        if (matches.empty()) result << "No matching patients.\r\n";
        setOutput(result.str());
        return;
    }
    case ACT_HISTORY: {
        int patientId = 0;
        if (!integer("history-patient-id", patientId) || !patients_.findById(patientId)) {
            message("Patient not found.", true); return;
        }
        setOutput(ReportGenerator::appointmentTable(appointments_.history(patientId), doctors_, patients_));
        return;
    }
    case ACT_LOAD_SLOTS: loadSlots(false); return;
    case ACT_BOOK: bookSelectedSlot(); return;
    case ACT_LOAD_RESCHEDULE_SLOTS: loadSlots(true); return;
    case ACT_RESCHEDULE: rescheduleSelectedSlot(); return;
    case ACT_CANCEL: case ACT_CHECK_IN: case ACT_NO_SHOW: {
        int appointmentId = 0;
        if (!integer("status-id", appointmentId)) { message("Enter a valid appointment ID.", true); return; }
        AppointmentStatus target = id == ACT_CANCEL ? AppointmentStatus::CANCELLED
                                : id == ACT_CHECK_IN ? AppointmentStatus::CHECKED_IN
                                : AppointmentStatus::NO_SHOW;
        if (!appointments_.changeStatus(appointmentId, target, Role::RECEPTIONIST, 0, error)) message(error, true);
        else message("Appointment status updated to " + statusToString(target) + ".");
        return;
    }
    case ACT_DAILY_REPORT: generateDailyReport(); return;
    case ACT_ADD_DOCTOR: {
        int doctorId = doctors_.addDoctor(text("doctor-name"), text("doctor-specialty"), error);
        if (!doctorId) message(error, true);
        else { message("Doctor added. Doctor ID: " + to_string(doctorId)); listDoctors(); }
        return;
    }
    case ACT_EDIT_DOCTOR: {
        int doctorId = 0;
        if (!integer("doctor-id", doctorId)) { message("Enter a doctor ID to edit.", true); return; }
        if (!doctors_.editDoctor(doctorId, text("doctor-name"), text("doctor-specialty"), error)) message(error, true);
        else { message("Doctor profile updated."); listDoctors(); }
        return;
    }
    case ACT_SAVE_SCHEDULE: {
        int doctorId = 0, slotMinutes = 0;
        array<bool, 7> days{};
        if (!integer("schedule-doctor-id", doctorId) || !integer("schedule-slot", slotMinutes) ||
            !parseDays(text("schedule-days"), days)) {
            message("Check the doctor ID, slot length, and working-day values.", true); return;
        }
        if (!doctors_.setSchedule(doctorId, days, text("schedule-start"), text("schedule-end"), slotMinutes, error))
            message(error, true);
        else message("Doctor schedule updated. Review existing appointments for this doctor.");
        return;
    }
    case ACT_ADD_OFF_DAY: case ACT_REMOVE_OFF_DAY: {
        int doctorId = 0;
        if (!integer("schedule-doctor-id", doctorId)) { message("Enter a doctor ID.", true); return; }
        bool ok = id == ACT_ADD_OFF_DAY
            ? doctors_.addOffDate(doctorId, text("off-date"), error)
            : doctors_.removeOffDate(doctorId, text("off-date"), error);
        if (!ok) message(error, true);
        else message(id == ACT_ADD_OFF_DAY ? "Off day added." : "Off day removed.");
        return;
    }
    case ACT_ADD_USER: {
        Role role;
        int doctorId = 0;
        if (!roleFromString(text("account-role"), role)) { message("Enter administrator, receptionist, or doctor.", true); return; }
        if (!integer("account-doctor-id", doctorId)) { message("Enter a valid doctor profile ID, or 0.", true); return; }
        int userId = users_.addUser(text("account-username"), text("account-password"),
                                    text("account-name"), role, doctorId, error);
        if (!userId) message(error, true);
        else { message("Account created. User ID: " + to_string(userId)); listUsers(); }
        return;
    }
    case ACT_TOGGLE_USER: {
        int userId = 0;
        if (!integer("toggle-user-id", userId)) { message("Enter a valid user ID.", true); return; }
        const User* user = users_.findById(userId);
        if (!user) { message("User not found.", true); return; }
        const bool activate = !user->isActive();
        if (!users_.setActive(userId, activate, session_.id(), error)) message(error, true);
        else {
            listUsers();
            message(activate ? "Account activated." : "Account deactivated.");
        }
        return;
    }
    case ACT_DOCTOR_SCHEDULE: doctorSchedule(); return;
    case ACT_COMPLETE_VISIT: completeVisit(); return;
    case ACT_SAVE_NOTE: saveVisitNote(); return;
    case ACT_CHANGE_PASSWORD: changePassword(); return;
    default: return;
    }
}


