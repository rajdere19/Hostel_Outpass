# HostelPass — Hostel Outpass Management System

**HostelPass** is a modern desktop application built with **C++17** and **Qt 6** (`Qt6::Widgets`, `Qt6::Sql`) backed by **SQLite**, designed to digitize hostel gate-pass applications, warden approvals, cryptographic gate code verification, and late-return auditing.

---

## Key Features

### Student Portal
- **Self-Registration & Authentication:** Validates Student IDs (`^S[0-9]{3,}$`) and 10-digit phone numbers; issues 60-minute HMAC-SHA256 **JWT** session tokens.
- **Dashboard Analytics:** Live metric cards (Total Requests, Approved/Active, Pending, Completed) and active pass status banner showing the generated gate code.
- **Outpass Application:** Calendar date picker, category selector (`Personal`, `Medical`, `College Work`, `Home Visit`, `Emergency`), departure/return time validation, and automatic form reset on submission.
- **My Outpasses & Profile:** Searchable history and activity tables with color-coded status badges (`PENDING`, `APPROVED`, `OUT`, `RETURNED`, `LATE RETURNED`, `REJECTED`).

### Warden Workspace
- **Live Metrics Overview:** Real-time counters for Registered Students, Pending Approvals, Currently Checked Out, and Late Returns.
- **Students Directory:** Searchable table of registered residents (ID, full name, branch, academic year, room, phone, username).
- **Pending Approvals Queue:** Displays student name, ID, schedule, and reason; one-click **Approve** generates a unique `GV-XXXXXX` verification code.
- **Gate Security Verification Terminal:** Two-step manual code verification:
  1. **First Entry:** Records departure timestamp (`check_out_time`) and marks the pass as `OUT`.
  2. **Second Entry:** Records arrival timestamp (`check_in_time`) and automatically evaluates `Returned On Time` vs `Returned Late by Xh Ym`.
- **Complete Outpass Records:** Full audit trail with status filter dropdown and live search.

---

## Technology Stack

| Layer | Technologies | Project Files |
|---|---|---|
| **Front-End (UI)** | C++17, Qt 6 Widgets (`Qt6::Widgets`, `Qt6::Gui`, `Qt6::Svg`) | `mainwindow.h`, `mainwindow.cpp`, `main.cpp`, `mainwindow.ui` |
| **Styling & Assets** | QSS (Qt Style Sheets), Embedded SVG via QRC | `resources/styles.qss`, `resources/*.svg`, `resources/app.qrc` |
| **Back-End & Security** | C++17 OOP Domain Layer, Qt Core, Salted SHA-256, HS256 JWT | `user.*`, `student.*`, `warden.*`, `outpass.*`, `jwtmanager.*`, `datamanager.*` |
| **Database** | SQLite 3 (`QSQLITE` via `Qt6::Sql`) | `database/hostelpass.db` (`students` & `outpasses` tables) |
| **Build System** | CMake 3.16+, MinGW-w64 GCC, Ninja | `CMakeLists.txt`, `run.bat` |

---

## OOP Concepts Implemented

- **Abstraction & Pure Virtual Interface:** `User` (`user.h`) defines pure virtual `displayRole() = 0`; `DataManager` abstracts SQLite queries, transactions, and code generation behind clean APIs; `JwtManager` abstracts HMAC-SHA256 signing and verification.
- **Inheritance:** `Student : public User` (`student.h`) and `Warden : public User` (`warden.h`) share authentication credentials while extending role-specific properties; `MainWindow : public QMainWindow` and `BadgeDelegate : public QStyledItemDelegate` extend Qt base classes.
- **Encapsulation:** Private/protected member variables (`m_username`, `m_password`, `m_status`, `m_db`, etc.) exposed only via validated methods (`checkPassword()`, `addStudent()`, `updateStatus()`, `verifyGateCode()`).
- **Polymorphism:** Runtime method overriding via `displayRole() override` and `BadgeDelegate::paint()` / `sizeHint() override`, plus compile-time constructor and default-parameter overloading.
- **Composition & RAII:** `MainWindow` composes `DataManager`; `~DataManager()` automatically closes the SQLite database connection on destruction.

---

## Project Structure

```text
Hostel_Outpass/
├── CMakeLists.txt
├── main.cpp
├── mainwindow.h / mainwindow.cpp / mainwindow.ui
├── user.h / user.cpp
├── student.h / student.cpp
├── warden.h / warden.cpp
├── outpass.h / outpass.cpp
├── datamanager.h / datamanager.cpp
├── jwtmanager.h / jwtmanager.cpp
├── run.bat
└── resources/
    ├── app.qrc
    ├── styles.qss
    └── *.svg
```

---

## Build & Run

### Prerequisites
- **Qt 6** (with `Widgets` and `Sql` modules, e.g., Qt 6.12.0 MinGW 64-bit)
- **CMake 3.16+**, **MinGW-w64 (`g++`)**, and **Ninja** (or MinGW Makefiles)

### Build Commands
```powershell
cmake -S . -B build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug -G Ninja
cmake --build build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug
```

### Database CLI Utilities & Launch
```powershell
# Optional: reset or populate sample records
.\build\Desktop_Qt_6_12_0_MinGW_64_bit_Debug\Hostel_Outpass.exe --clear-data
.\build\Desktop_Qt_6_12_0_MinGW_64_bit_Debug\Hostel_Outpass.exe --seed-demo

# Launch the application
.\run.bat
```

### Default Sample Credentials (after `--seed-demo`)
- **Warden:** Username `warden` | Password `warden123`
- **Students:** Username/ID `ishaan` (`S301`), `meera` (`S302`), `siddharth` (`S303`), `kavya` (`S304`), `arjun` (`S305`), `nandini` (`S306`) | Password `student123`
