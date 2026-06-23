#include "course_ops.h"
#include <iostream>
#include <iomanip>
#include <cstring>

// ── Row converters ────────────────────────────────────────────────────────────
Course rowToCourse(const Table& t, int row) {
    Course c;
    safeCopy(c.code,    t.data[row][0]);
    safeCopy(c.title,   t.data[row][1]);
    safeCopy(c.credits, t.data[row][2]);
    safeCopy(c.seats,   t.data[row][3]);
    safeCopy(c.prereq,  t.data[row][4]);
    return c;
}

Enrollment rowToEnrollment(const Table& t, int row) {
    Enrollment e;
    safeCopy(e.roll,       t.data[row][0]);
    safeCopy(e.courseCode, t.data[row][1]);
    safeCopy(e.semester,   t.data[row][2]);
    safeCopy(e.status,     t.data[row][3]);
    return e;
}

// ── findCourse ────────────────────────────────────────────────────────────────
Course findCourse(const char* code) {
    Course empty; empty.code[0] = '\0';
    Table t = readTXT(CRS_FILE);
    int r = findRow(t, 0, code);
    if (r == -1) return empty;
    return rowToCourse(t, r);
}

// ── countEnrolled ─────────────────────────────────────────────────────────────
int countEnrolled(const char* courseCode, const char* semester) {
    Table t = readTXT(ENR_FILE);
    int count = 0;
    for (int r = 0; r < t.rows; r++) {
        if (strEqCI(t.data[r][1], courseCode) &&
            strEqCI(t.data[r][2], semester)   &&
            strEqCI(t.data[r][3], "enrolled"))
            count++;
    }
    return count;
}

// ── getCreditLoad ─────────────────────────────────────────────────────────────
int getCreditLoad(const char* roll, const char* semester) {
    Table enr = readTXT(ENR_FILE);
    Table crs = readTXT(CRS_FILE);
    int total = 0;
    for (int r = 0; r < enr.rows; r++) {
        if (strEqCI(enr.data[r][0], roll)       &&
            strEqCI(enr.data[r][2], semester)    &&
            strEqCI(enr.data[r][3], "enrolled")) {
            // find course credits
            int cr = findRow(crs, 0, enr.data[r][1]);
            if (cr != -1) {
                int credits = 0;
                for (int k = 0; crs.data[cr][2][k]; k++)
                    if (crs.data[cr][2][k] >= '0' && crs.data[cr][2][k] <= '9')
                        credits = credits * 10 + (crs.data[cr][2][k] - '0');
                total += credits;
            }
        }
    }
    return total;
}

// ── checkPrerequisite ─────────────────────────────────────────────────────────
bool checkPrerequisite(const char* roll, const char* courseCode) {
    Course c = findCourse(courseCode);
    if (c.code[0] == '\0') return false;
    if (strEqCI(c.prereq, "NONE") || c.prereq[0] == '\0') return true;

    // Check grades file: student must have non-F grade in prereq course
    Table g = readTXT("grades.txt");
    for (int r = 0; r < g.rows; r++) {
        if (strEqCI(g.data[r][0], roll) &&
            strEqCI(g.data[r][1], c.prereq)) {
            // col 5 = letter grade
            if (g.data[r][5][0] != '\0' && !strEqCI(g.data[r][5], "F"))
                return true;
        }
    }
    return false;
}

// ── enrollStudent ─────────────────────────────────────────────────────────────
EnrollResult enrollStudent(const char* roll, const char* courseCode, const char* semester) {
    // 1. Student exists and is active
    Student stu = searchByRoll(roll);
    if (stu.roll[0] == '\0')         return ENROLL_STUDENT_NOT_FOUND;
    if (!strEqCI(stu.status,"active")) return ENROLL_STUDENT_INACTIVE;

    // 2. Course exists
    Course c = findCourse(courseCode);
    if (c.code[0] == '\0')           return ENROLL_COURSE_NOT_FOUND;

    // 3. Seats available
    int enrolled = countEnrolled(courseCode, semester);
    int seats = 0;
    for (int k = 0; c.seats[k]; k++)
        if (c.seats[k] >= '0' && c.seats[k] <= '9')
            seats = seats * 10 + (c.seats[k] - '0');
    if (enrolled >= seats)           return ENROLL_NO_SEATS;

    // 4. Not already enrolled
    Table enr = readTXT(ENR_FILE);
    for (int r = 0; r < enr.rows; r++) {
        if (strEqCI(enr.data[r][0], roll)       &&
            strEqCI(enr.data[r][1], courseCode)  &&
            strEqCI(enr.data[r][2], semester)    &&
            strEqCI(enr.data[r][3], "enrolled"))
            return ENROLL_ALREADY_ENROLLED;
    }

    // 5. Credit load check
    int credits = 0;
    for (int k = 0; c.credits[k]; k++)
        if (c.credits[k] >= '0' && c.credits[k] <= '9')
            credits = credits * 10 + (c.credits[k] - '0');
    if (getCreditLoad(roll, semester) + credits > 21)
        return ENROLL_CREDIT_OVERLOAD;

    // 6. Prerequisite check
    if (!checkPrerequisite(roll, courseCode)) return ENROLL_PREREQ_NOT_MET;

    // Append enrollment
    const char* fields[ENR_COLS] = { roll, courseCode, semester, "enrolled" };
    char row[MAX_LINE]; row[0]='\0';
    buildRow(row, fields, ENR_COLS);
    appendTXT(ENR_FILE, row);
    return ENROLL_OK;
}

// ── dropCourse ────────────────────────────────────────────────────────────────
bool dropCourse(const char* roll, const char* courseCode, const char* semester) {
    // Check no attendance rows exist
    Table att = readTXT("attendance_log.txt");
    for (int r = 0; r < att.rows; r++) {
        if (strEqCI(att.data[r][0], roll) && strEqCI(att.data[r][1], courseCode)) {
            std::cout << "[ERROR] Cannot drop: attendance records exist.\n";
            return false;
        }
    }
    Table enr = readTXT(ENR_FILE);
    bool found = false;
    for (int r = 0; r < enr.rows; r++) {
        if (strEqCI(enr.data[r][0], roll)      &&
            strEqCI(enr.data[r][1], courseCode) &&
            strEqCI(enr.data[r][2], semester)   &&
            strEqCI(enr.data[r][3], "enrolled")) {
            safeCopy(enr.data[r][3], "dropped");
            found = true;
        }
    }
    if (!found) { std::cout << "[ERROR] Enrollment not found.\n"; return false; }
    writeTXT(ENR_FILE, ENR_HEADER, enr);
    std::cout << "[OK] Course dropped.\n";
    return true;
}

// ── listEnrolledStudents ──────────────────────────────────────────────────────
int listEnrolledStudents(const char* courseCode, const char* semester, Student out[], int maxOut) {
    Table enr = readTXT(ENR_FILE);
    int count = 0;
    for (int r = 0; r < enr.rows && count < maxOut; r++) {
        if (strEqCI(enr.data[r][1], courseCode) &&
            strEqCI(enr.data[r][2], semester)   &&
            strEqCI(enr.data[r][3], "enrolled")) {
            out[count++] = searchByRoll(enr.data[r][0]);
        }
    }
    return count;
}

// ── addCourse ────────────────────────────────────────────────────────────────
bool addCourse(const Course& c) {
    Table t = readTXT(CRS_FILE);
    if (rowExists(t, 0, c.code)) {
        std::cout << "[ERROR] Course " << c.code << " already exists.\n";
        return false;
    }
    const char* fields[CRS_COLS] = { c.code, c.title, c.credits, c.seats, c.prereq };
    char row[MAX_LINE]; row[0]='\0';
    buildRow(row, fields, CRS_COLS);
    appendTXT(CRS_FILE, row);
    std::cout << "[OK] Course " << c.code << " added.\n";
    return true;
}

// ── printEnrollResult ─────────────────────────────────────────────────────────
void printEnrollResult(EnrollResult r) {
    switch(r) {
        case ENROLL_OK:               std::cout << "[OK] Enrolled successfully.\n"; break;
        case ENROLL_STUDENT_NOT_FOUND:std::cout << "[ERROR] Student not found.\n"; break;
        case ENROLL_STUDENT_INACTIVE: std::cout << "[ERROR] Student is inactive.\n"; break;
        case ENROLL_COURSE_NOT_FOUND: std::cout << "[ERROR] Course not found.\n"; break;
        case ENROLL_NO_SEATS:         std::cout << "[ERROR] No seats available.\n"; break;
        case ENROLL_ALREADY_ENROLLED: std::cout << "[ERROR] Already enrolled.\n"; break;
        case ENROLL_CREDIT_OVERLOAD:  std::cout << "[ERROR] Credit limit (21 hrs) exceeded.\n"; break;
        case ENROLL_PREREQ_NOT_MET:   std::cout << "[ERROR] Prerequisite not satisfied.\n"; break;
    }
}

void printCourseHeader() {
    std::cout << std::left
              << std::setw(10) << "Code"
              << std::setw(30) << "Title"
              << std::setw(8)  << "Credits"
              << std::setw(8)  << "Seats"
              << std::setw(10) << "Prereq"
              << "\n"
              << std::string(66, '-') << "\n";
}

void printCourse(const Course& c) {
    std::cout << std::left
              << std::setw(10) << c.code
              << std::setw(30) << c.title
              << std::setw(8)  << c.credits
              << std::setw(8)  << c.seats
              << std::setw(10) << c.prereq
              << "\n";
}
