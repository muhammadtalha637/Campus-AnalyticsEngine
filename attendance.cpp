#include "attendance.h"
#include <iostream>
#include <iomanip>
#include <cstring>

// Backup storage (in-memory, pre-session snapshot)
static Table g_attBackup;
static bool  g_hasBackup = false;

AttendanceRecord rowToAttendance(const Table& t, int row) {
    AttendanceRecord a;
    safeCopy(a.roll,       t.data[row][0]);
    safeCopy(a.courseCode, t.data[row][1]);
    safeCopy(a.date,       t.data[row][2]);
    safeCopy(a.status,     t.data[row][3]);
    return a;
}

// ── markAttendance ────────────────────────────────────────────────────────────
void markAttendance(const char* courseCode, const char* semester, const char* date) {
    // Save backup before writing
    g_attBackup = readTXT(ATT_FILE);
    g_hasBackup = true;

    Student enrolled[MAX_ROWS];
    int n = listEnrolledStudents(courseCode, semester, enrolled, MAX_ROWS);
    if (n == 0) { std::cout << "No enrolled students found.\n"; return; }

    std::cout << "\nMarking attendance for " << courseCode << " | " << date << "\n";
    std::cout << "Enter P (Present), A (Absent), L (Late) for each student:\n\n";

    for (int i = 0; i < n; i++) {
        char status[4] = "";
        while (true) {
            std::cout << "  " << enrolled[i].roll << " " << enrolled[i].name << ": ";
            std::cin >> status;
            // to uppercase
            if (status[0]>='a' && status[0]<='z') status[0] -= 32;
            if (status[0]=='P'||status[0]=='A'||status[0]=='L') break;
            std::cout << "  [Invalid] Enter P, A, or L.\n";
        }
        char statusStr[4] = { status[0], '\0' };
        const char* fields[ATT_COLS] = { enrolled[i].roll, courseCode, date, statusStr };
        char row[MAX_LINE]; row[0]='\0';
        buildRow(row, fields, ATT_COLS);
        appendTXT(ATT_FILE, row);
    }
    std::cout << "[OK] Attendance saved for " << date << ".\n";
}

// ── getAttendancePct ──────────────────────────────────────────────────────────
double getAttendancePct(const char* roll, const char* courseCode) {
    Table t = readTXT(ATT_FILE);
    int total = 0, present = 0, late = 0;
    for (int r = 0; r < t.rows; r++) {
        if (strEqCI(t.data[r][0], roll) && strEqCI(t.data[r][1], courseCode)) {
            total++;
            if (strEqCI(t.data[r][3], "P"))      present++;
            else if (strEqCI(t.data[r][3], "L")) late++;
        }
    }
    if (total == 0) return 100.0; // no sessions yet → not a defaulter
    return (present + 0.5 * late) / (double)total * 100.0;
}

// ── getShortageList ───────────────────────────────────────────────────────────
int getShortageList(const char* courseCode, const char* semester,
                    Student out[], int maxOut, double pctOut[]) {
    Student enrolled[MAX_ROWS];
    int n = listEnrolledStudents(courseCode, semester, enrolled, MAX_ROWS);
    int count = 0;
    for (int i = 0; i < n && count < maxOut; i++) {
        double pct = getAttendancePct(enrolled[i].roll, courseCode);
        if (pct < 75.0) {
            out[count]    = enrolled[i];
            pctOut[count] = pct;
            count++;
        }
    }
    return count;
}

// ── undoLastSession ───────────────────────────────────────────────────────────
bool undoLastSession(const char* courseCode, const char* date) {
    if (!g_hasBackup) {
        std::cout << "[ERROR] No backup available to undo.\n";
        return false;
    }
    writeTXT(ATT_FILE, ATT_HEADER, g_attBackup);
    g_hasBackup = false;
    std::cout << "[OK] Last session (" << date << ") for " << courseCode << " has been undone.\n";
    return true;
}

// ── printDailySheet ───────────────────────────────────────────────────────────
void printDailySheet(const char* courseCode, const char* date) {
    Table t = readTXT(ATT_FILE);
    std::cout << "\n";
    std::cout << std::string(55, '=') << "\n";
    std::cout << "  Daily Attendance Sheet  |  " << courseCode << "  |  " << date << "\n";
    std::cout << std::string(55, '=') << "\n";
    std::cout << std::left << std::setw(14) << "Roll"
              << std::setw(25) << "Name"
              << std::setw(8)  << "Status" << "\n";
    std::cout << std::string(47, '-') << "\n";

    bool any = false;
    for (int r = 0; r < t.rows; r++) {
        if (strEqCI(t.data[r][1], courseCode) && strEqCI(t.data[r][2], date)) {
            Student s = searchByRoll(t.data[r][0]);
            std::cout << std::left << std::setw(14) << t.data[r][0]
                      << std::setw(25) << s.name
                      << std::setw(8)  << t.data[r][3] << "\n";
            any = true;
        }
    }
    if (!any) std::cout << "  No records found for this date.\n";
    std::cout << std::string(55, '=') << "\n";
}
