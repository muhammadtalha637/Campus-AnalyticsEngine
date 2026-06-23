#include "student_ops.h"
#include <iostream>
#include <iomanip>
#include <cstring>

// Static buffer for listActiveStudents
static Student g_stuBuf[MAX_ROWS];

// ── validateRoll: BSAI-YY-XXX ────────────────────────────────────────────────
bool validateRoll(const char* roll) {
    // Must be exactly 11 chars: B S A I - d d - d d d
    if (strlen(roll) != 11) return false;
    // Prefix BSAI
    if (roll[0]!='B'||roll[1]!='S'||roll[2]!='A'||roll[3]!='I') return false;
    if (roll[4] != '-') return false;
    if (roll[5]<'0'||roll[5]>'9') return false;
    if (roll[6]<'0'||roll[6]>'9') return false;
    if (roll[7] != '-') return false;
    if (roll[8]<'0'||roll[8]>'9') return false;
    if (roll[9]<'0'||roll[9]>'9') return false;
    if (roll[10]<'0'||roll[10]>'9') return false;
    return true;
}

// ── rowToStudent ─────────────────────────────────────────────────────────────
Student rowToStudent(const Table& t, int row) {
    Student s;
    safeCopy(s.roll,   t.data[row][0]);
    safeCopy(s.name,   t.data[row][1]);
    safeCopy(s.dept,   t.data[row][2]);
    safeCopy(s.cgpa,   t.data[row][3]);
    safeCopy(s.status, t.data[row][4]);
    return s;
}

// ── addStudent ───────────────────────────────────────────────────────────────
bool addStudent(const Student& s) {
    // Validate roll format
    if (!validateRoll(s.roll)) {
        std::cout << "[ERROR] Invalid roll format. Must be BSAI-YY-XXX (e.g. BSAI-24-001)\n";
        return false;
    }
    // Check name has no digits
    for (int i = 0; s.name[i]; i++) {
        if (s.name[i] >= '0' && s.name[i] <= '9') {
            std::cout << "[ERROR] Name must not contain digits.\n";
            return false;
        }
    }
    // Validate CGPA
    double cgpa = 0.0;
    // manual atof
    bool dot = false; double frac = 1.0;
    for (int i = 0; s.cgpa[i]; i++) {
        if (s.cgpa[i] == '.') { dot = true; }
        else if (s.cgpa[i] >= '0' && s.cgpa[i] <= '9') {
            if (!dot) cgpa = cgpa * 10 + (s.cgpa[i] - '0');
            else { frac /= 10.0; cgpa += (s.cgpa[i]-'0') * frac; }
        }
    }
    if (cgpa < 0.0 || cgpa > 4.0) {
        std::cout << "[ERROR] CGPA must be in [0.0, 4.0].\n";
        return false;
    }
    // Check duplicate roll
    Table t = readTXT(STU_FILE);
    if (rowExists(t, 0, s.roll)) {
        std::cout << "[ERROR] Student with roll " << s.roll << " already exists.\n";
        return false;
    }
    // Append
    const char* fields[STU_COLS] = { s.roll, s.name, s.dept, s.cgpa, s.status };
    char row[MAX_LINE]; row[0]='\0';
    buildRow(row, fields, STU_COLS);
    appendTXT(STU_FILE, row);
    std::cout << "[OK] Student " << s.roll << " added.\n";
    return true;
}

// ── searchByRoll ─────────────────────────────────────────────────────────────
Student searchByRoll(const char* roll) {
    Student empty; empty.roll[0] = '\0';
    Table t = readTXT(STU_FILE);
    int r = findRow(t, 0, roll);
    if (r == -1) return empty;
    return rowToStudent(t, r);
}

// ── searchByName ─────────────────────────────────────────────────────────────
int searchByName(const char* substr, Student out[], int maxOut) {
    Table t = readTXT(STU_FILE);
    int count = 0;
    for (int r = 0; r < t.rows && count < maxOut; r++) {
        if (strContainsCI(t.data[r][1], substr))
            out[count++] = rowToStudent(t, r);
    }
    return count;
}

// ── updateStudent ────────────────────────────────────────────────────────────
bool updateStudent(const char* roll, int fieldIndex, const char* newValue) {
    if (fieldIndex == 0) { std::cout << "[ERROR] Cannot update roll number.\n"; return false; }
    Table t = readTXT(STU_FILE);
    int r = findRow(t, 0, roll);
    if (r == -1) { std::cout << "[ERROR] Student not found.\n"; return false; }
    safeCopy(t.data[r][fieldIndex], newValue);
    writeTXT(STU_FILE, STU_HEADER, t);
    std::cout << "[OK] Student " << roll << " updated.\n";
    return true;
}

// ── softDelete ───────────────────────────────────────────────────────────────
bool softDelete(const char* roll) {
    return updateStudent(roll, 4, "inactive");
}

// ── listActiveStudents (selection sort by roll) ───────────────────────────────
Student* listActiveStudents(int* n) {
    Table t = readTXT(STU_FILE);
    *n = 0;
    for (int r = 0; r < t.rows; r++) {
        if (strEqCI(t.data[r][4], "active"))
            g_stuBuf[(*n)++] = rowToStudent(t, r);
    }
    // Selection sort by roll (lexicographic)
    for (int i = 0; i < *n - 1; i++) {
        int minIdx = i;
        for (int j = i+1; j < *n; j++) {
            if (strcmp(g_stuBuf[j].roll, g_stuBuf[minIdx].roll) < 0)
                minIdx = j;
        }
        if (minIdx != i) {
            Student tmp = g_stuBuf[i];
            g_stuBuf[i] = g_stuBuf[minIdx];
            g_stuBuf[minIdx] = tmp;
        }
    }
    return g_stuBuf;
}

// ── printStudentHeader ───────────────────────────────────────────────────────
void printStudentHeader() {
    std::cout << std::left
              << std::setw(14) << "Roll"
              << std::setw(25) << "Name"
              << std::setw(10) << "Dept"
              << std::setw(8)  << "CGPA"
              << std::setw(10) << "Status"
              << "\n";
    std::cout << std::string(67, '-') << "\n";
}

// ── printStudent ─────────────────────────────────────────────────────────────
void printStudent(const Student& s) {
    std::cout << std::left
              << std::setw(14) << s.roll
              << std::setw(25) << s.name
              << std::setw(10) << s.dept
              << std::setw(8)  << s.cgpa
              << std::setw(10) << s.status
              << "\n";
}
