#ifndef ATTENDANCE_H
#define ATTENDANCE_H

#include "filehandler.h"
#include "course_ops.h"

// attendance_log.txt columns
// 0:roll  1:course_code  2:date  3:status (P/A/L)
#define ATT_FILE   "attendance_log.txt"
#define ATT_HEADER "roll,course_code,date,status"
#define ATT_COLS 4

struct AttendanceRecord {
    char roll[MAX_FIELD];
    char courseCode[MAX_FIELD];
    char date[MAX_FIELD];       // DD-MM-YYYY
    char status[MAX_FIELD];     // P / A / L
};

// Mark attendance for all enrolled students in a course+semester for a date
void   markAttendance(const char* courseCode, const char* semester, const char* date);

// Compute attendance % for roll+course: (P + 0.5*L) / total * 100
double getAttendancePct(const char* roll, const char* courseCode);

// Get students with attendance < 75% in course+semester; returns count
int    getShortageList(const char* courseCode, const char* semester,
                       Student out[], int maxOut, double pctOut[]);

// Undo last session (restore backup). Returns false if no backup.
bool   undoLastSession(const char* courseCode, const char* date);

// Print a formatted daily attendance sheet for course+date
void   printDailySheet(const char* courseCode, const char* date);

// Row converter
AttendanceRecord rowToAttendance(const Table& t, int row);

#endif
