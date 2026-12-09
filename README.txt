CLINIC APPOINTMENT SCHEDULING SYSTEM (CASS)
Project README

PROJECT OVERVIEW
CASS is a stand-alone Windows desktop application for managing appointments at a small outpatient clinic. It replaces paper-based appointment booking with a role-based application for handling patient records, doctor schedules, appointment slots, visit status, and reports.

REQUIREMENTS:

  To RUN:    Windows 10 or Windows 11, 64-bit.
             Nothing else is needed. The exe has no external DLL dependencies.

  To BUILD:  Visual Studio 2017 / 2019 / 2022 / 2026 with the
             "Desktop development with C++" workload installed
             (MSVC compiler + Windows 10/11 SDK).


PROJECT OBJECTIVES
- Reduce scheduling errors and prevent double-booking.
- Help reception staff find valid appointment slots and manage bookings.
- Give doctors a clear daily schedule.
- Track completed, cancelled, and missed appointments for clinic reporting.

USER ROLES AND MAIN FUNCTIONS
Administrator:
- Manage user accounts and roles.
- Add and edit doctor profiles and configure their working hours and off days.
- View appointment reports and summary information.

Receptionist:
- Register, search, edit, and view the appointment history of patients.
- View available doctor slots, book appointments, and reschedule or cancel bookings.
- Check patients in, record no-shows, and generate/filter reports.

Doctor:
- View a daily schedule.
- Mark checked-in visits as completed and add a short visit note.

The application validates input, restricts screens and actions by role, and tracks appointments through valid status changes. Scheduling checks doctor availability, working hours, off days, past dates, and existing active bookings.

TECHNICAL OVERVIEW
- Language: object-oriented C++ (C++17).
- Interface: native Windows desktop GUI using the Win32 API.
- Storage: local CSV files; no database server, internet connection, or external application is required.
- Data files are created under a `data` folder next to the executable (including users, doctors, patients, and appointments). The application loads saved data at startup and writes changes locally.
- Passwords are stored as hashes rather than plain-text values.

SYSTEM REQUIREMENTS AND COMPATIBILITY
The included prebuilt application is for 64-bit Windows 10 or Windows 11. It was built with Visual Studio 2026 (MSVC v145) and statically links the MSVC runtime. Visual Studio and a separate Visual C++ Redistributable should not be needed to run the included executable on a supported Windows computer. The app uses Windows system libraries and does not run natively on macOS or Linux.

To build the source, use Visual Studio 2026 with the “Desktop development with C++” workload, MSVC Build Tools for x64/x86 (Latest), and a Windows 10/11 SDK. A different Visual Studio release may need the project retargeted to a toolset installed on that computer.

RUN THE INCLUDED APPLICATION
1. Extract the submitted ZIP to a writable location (for example, Documents or Desktop).
2. Open the extracted project folder, whatever name you gave that folder. Keep its contents and subfolders together.
3. Run `CASS.exe`.
4. On first launch, the application creates its `data` folder beside the executable and creates the initial administrator account:
   Username: admin
   Password: admin123
5. Sign in and change the default password. The submission contains no patient records; it starts with fresh data.

Do not move the EXE by itself. Keep it in the project folder; the application creates its data folder beside the executable. Extract and run from a writable location rather than a protected folder such as Program Files.

BUILD FROM SOURCE IN VISUAL STUDIO
1. Open the extracted project folder. Its name can be changed; the instructions use paths relative to that folder.
2. Open `CASS.sln` from the project folder.
3. Select `Release` and `x64` in the Visual Studio toolbar.
4. Select Build > Build Solution (or press Ctrl+Shift+B).
5. Run the generated `CASS.exe`.

IMPORTANT SUBMISSION FILES
- `CASS.sln` — Visual Studio solution to open.
- `CASS.vcxproj` — C++ project settings and list of source files.
- `src` — all C++ source and header files needed to build the application.
- `CASS.exe` — prebuilt application for direct launch.
- `README.txt` — project description and run/build instructions.
- 'Report.pdf'- Contains srs . design analysis and testing.



FOLDER-NAME INDEPENDENCE
You may rename the extracted project folder or the ZIP file. No README changes are needed: all paths above are relative to the extracted project folder or to the executable. Open `CASS.sln` from that folder, and keep the internal files and folders in their listed locations.

DATA AND PRIVACY
The `data` folder is generated when the application first runs and is intentionally not included in this clean submission. It contains local clinic records. Do not distribute that folder if it contains real patient information. The default administrator password is for initial setup only; change it after the first sign-in.

