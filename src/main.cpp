#include "WindowsGUI.h"
#include "AppointmentManager.h"
#include "DoctorManager.h"
#include "PatientManager.h"
#include "UserManager.h"
#include "Utils.h"

#include <sstream>
#include <string>
#include <windows.h>
using namespace std;

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    try {
        // Keep CSV storage beside the executable, even when the app is launched from another folder.
        char executablePath[MAX_PATH]{};
        const DWORD pathLength = GetModuleFileNameA(nullptr, executablePath, MAX_PATH);
        if (pathLength == 0 || pathLength >= MAX_PATH) {
            MessageBoxA(nullptr, "Could not locate the application folder.", "CASS - Startup error",
                        MB_OK | MB_ICONERROR);
            return 1;
        }
        string executableLocation(executablePath);
        const size_t separator = executableLocation.find_last_of("\\/");
        if (separator == string::npos) {
            MessageBoxA(nullptr, "Could not open the application folder.", "CASS - Startup error",
                        MB_OK | MB_ICONERROR);
            return 1;
        }
        const string applicationDirectory = executableLocation.substr(0, separator);
        if (!SetCurrentDirectoryA(applicationDirectory.c_str())) {
            MessageBoxA(nullptr, "Could not open the application folder.", "CASS - Startup error",
                        MB_OK | MB_ICONERROR);
            return 1;
        }

        // Each project copy stores records beside its own executable, never in a shared working directory.
        const string dataDirectory = applicationDirectory + "\\data\\";
        if (!Utils::ensureDirectory(applicationDirectory + "\\data")) {
            MessageBoxA(nullptr, "Could not create the data folder beside the application.",
                        "CASS - Startup error", MB_OK | MB_ICONERROR);
            return 1;
        }

        DoctorManager doctors(dataDirectory + "doctors.csv");
        PatientManager patients(dataDirectory + "patients.csv");
        UserManager users(dataDirectory + "users.csv", doctors);
        AppointmentManager appointments(dataDirectory + "appointments.csv", doctors, patients);

        int skippedDoctors = doctors.load();
        int skippedPatients = patients.load();
        int skippedUsers = users.load();
        int skippedAppointments = appointments.load();
        int skipped = skippedDoctors + skippedPatients + skippedUsers + skippedAppointments;
        if (skipped > 0) {
            string warning = "Some malformed data rows were skipped while loading (" + to_string(skipped) + ").";
            MessageBoxA(nullptr, warning.c_str(), "CASS - Data warning", MB_OK | MB_ICONWARNING);
        }
        if (users.ensureDefaultAdmin()) {
            MessageBoxA(nullptr,
                        "First run administrator created. Username: admin  Password: admin123",
                        "CASS - First run", MB_OK | MB_ICONINFORMATION);
        }

        WindowsGUI application(instance, users, patients, doctors, appointments);
        return application.run(showCommand);
    } catch (const exception& error) {
        MessageBoxA(nullptr, error.what(), "CASS - Startup error", MB_OK | MB_ICONERROR);
        return 1;
    }
}
