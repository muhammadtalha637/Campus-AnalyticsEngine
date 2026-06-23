#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstring>
#include "filehandler.h"
#include "student_ops.h"
#include "course_ops.h"
#include "attendance.h"
#include "grades.h"
#include "fee_tracker.h"
#include "reports.h"

// ── Input helpers ─────────────────────────────────────────────────────────────
static void readLine(char* buf, int maxLen) {
    std::cin.ignore(10000, '\n');  // flush
    int i=0; char c;
    while (i < maxLen-1 && std::cin.get(c) && c!='\n') buf[i++]=c;
    buf[i]='\0';
    trimStr(buf);
}

static void readLineNF(char* buf, int maxLen) { // no flush version
    int i=0; char c;
    while (i < maxLen-1 && std::cin.get(c) && c!='\n') buf[i++]=c;
    buf[i]='\0';
    trimStr(buf);
}

static void clearScreen() {
    // Print blank lines for a clean look without OS-specific system calls
    for (int i=0; i<3; i++) std::cout << "\n";
}

static void pause() {
    std::cout << "\n  [Press ENTER to continue]";
    char dummy[4];
    std::cin.ignore(10000,'\n');
    std::cin.getline(dummy,4);
}

// ── Banner ────────────────────────────────────────────────────────────────────
static void printBanner() {
    std::cout << "\n";
    std::cout << "  ╔══════════════════════════════════════════════════════╗\n";
    std::cout << "  ║         CAMPUS ANALYTICS ENGINE  v1.0                ║\n";
    std::cout << "  ║         BS Artificial Intelligence                   ║\n";
    std::cout << "  ╚══════════════════════════════════════════════════════╝\n\n";
}

// ============================================================================
//  SEARCH-AS-YOU-TYPE (Bonus feature)
// ============================================================================
static void searchAsYouType() {
    std::cout << "\n  === Search Student (type to filter, ENTER to finish) ===\n";
    std::cout << "  Type characters one at a time. Results update after each.\n\n";

    char prefix[MAX_FIELD] = "";
    int  plen = 0;

    while (true) {
        // Display current matches
        clearScreen();
        std::cout << "  Filter: [" << prefix << "]\n";
        std::cout << "  " << std::string(60,'-') << "\n";
        std::cout << "  " << std::left << std::setw(14) << "Roll"
                  << std::setw(25) << "Name"
                  << std::setw(8)  << "CGPA"
                  << std::setw(10) << "Status" << "\n";
        std::cout << "  " << std::string(57,'-') << "\n";

        Table t = readTXT(STU_FILE);
        int matchCount = 0;
        for (int r=0; r<t.rows; r++) {
            // Check if name or roll starts with / contains prefix
            bool nameMatch = false, rollMatch = false;
            // prefix match on roll
            if ((int)strlen(prefix) == 0) { nameMatch=true; }
            else {
                // substr check on name
                nameMatch = strContainsCI(t.data[r][1], prefix);
                // prefix check on roll
                int pl = (int)strlen(prefix);
                if (pl <= (int)strlen(t.data[r][0])) {
                    char sub[MAX_FIELD];
                    for(int k=0;k<pl;k++) sub[k]=t.data[r][0][k];
                    sub[pl]='\0';
                    if (strEqCI(sub, prefix)) rollMatch=true;
                }
            }
            if (nameMatch || rollMatch) {
                std::cout << "  " << std::left << std::setw(14) << t.data[r][0]
                          << std::setw(25) << t.data[r][1]
                          << std::setw(8)  << t.data[r][3]
                          << std::setw(10) << t.data[r][4] << "\n";
                matchCount++;
            }
        }
        if (matchCount==0) std::cout << "  No matches found.\n";
        std::cout << "\n  (" << matchCount << " result(s))  ";
        std::cout << "Enter char (BACKSPACE=erase, ENTER=done, Q=quit): ";

        // Read single character
        char ch = '\0';
        std::cin.get(ch);
        if (ch == '\n') break;            // ENTER → done
        if (ch == 'Q' || ch == 'q') break;
        if (ch == 127 || ch == 8) {       // backspace
            if (plen > 0) { prefix[--plen] = '\0'; }
        } else if (plen < MAX_FIELD-2) {
            prefix[plen++] = ch;
            prefix[plen]   = '\0';
        }
    }
    std::cout << "\n";
}

// ============================================================================
//  LEVEL 3 MENUS
// ============================================================================

// ── Student sub-menu ──────────────────────────────────────────────────────────
static void menuStudents() {
    int choice = 0;
    while (true) {
        clearScreen();
        std::cout << "  ┌─── STUDENT MANAGEMENT ───────────────────────┐\n";
        std::cout << "  │  1. Add Student                               │\n";
        std::cout << "  │  2. Search by Roll                            │\n";
        std::cout << "  │  3. Search by Name (substring)                │\n";
        std::cout << "  │  4. Search As You Type (live filter)          │\n";
        std::cout << "  │  5. Update Student Field                      │\n";
        std::cout << "  │  6. Deactivate Student (soft delete)          │\n";
        std::cout << "  │  7. List All Active Students                  │\n";
        std::cout << "  │  0. Back                                      │\n";
        std::cout << "  └───────────────────────────────────────────────┘\n";
        std::cout << "  Choice: ";
        std::cin >> choice;

        char buf[MAX_FIELD], buf2[MAX_FIELD];

        if (choice == 0) break;

        else if (choice == 1) {
            Student s;
            std::cout << "  Roll (BSAI-YY-XXX): "; std::cin >> s.roll;
            std::cout << "  Name: "; readLine(s.name, MAX_FIELD);
            std::cout << "  Department: "; readLineNF(s.dept, MAX_FIELD);
            std::cout << "  CGPA (0.0-4.0): "; std::cin >> s.cgpa;
            safeCopy(s.status, "active");
            addStudent(s);
            pause();
        }
        else if (choice == 2) {
            std::cout << "  Roll: "; std::cin >> buf;
            Student s = searchByRoll(buf);
            if (s.roll[0]=='\0') std::cout << "  [Not found]\n";
            else { printStudentHeader(); printStudent(s); }
            pause();
        }
        else if (choice == 3) {
            std::cout << "  Name substring: "; readLine(buf, MAX_FIELD);
            Student res[MAX_ROWS]; int n = searchByName(buf, res, MAX_ROWS);
            printStudentHeader();
            for (int i=0;i<n;i++) printStudent(res[i]);
            std::cout << "  " << n << " result(s).\n";
            pause();
        }
        else if (choice == 4) {
            searchAsYouType();
            pause();
        }
        else if (choice == 5) {
            std::cout << "  Roll: "; std::cin >> buf;
            std::cout << "  Field to update:\n";
            std::cout << "    1=Name  2=Dept  3=CGPA  4=Status\n";
            int fi; std::cin >> fi;
            std::cout << "  New value: "; readLine(buf2, MAX_FIELD);
            updateStudent(buf, fi, buf2);
            pause();
        }
        else if (choice == 6) {
            std::cout << "  Roll to deactivate: "; std::cin >> buf;
            softDelete(buf);
            pause();
        }
        else if (choice == 7) {
            int n=0; Student* stus = listActiveStudents(&n);
            printStudentHeader();
            for (int i=0;i<n;i++) printStudent(stus[i]);
            std::cout << "  Total: " << n << "\n";
            pause();
        }
    }
}

// ── Course sub-menu ───────────────────────────────────────────────────────────
static void menuCourses() {
    int choice = 0;
    while (true) {
        clearScreen();
        std::cout << "  ┌─── COURSE & ENROLLMENT ───────────────────────┐\n";
        std::cout << "  │  1. Add Course                                 │\n";
        std::cout << "  │  2. List All Courses                           │\n";
        std::cout << "  │  3. Enroll Student in Course                   │\n";
        std::cout << "  │  4. Drop Course                                │\n";
        std::cout << "  │  5. View Credit Load                           │\n";
        std::cout << "  │  6. List Enrolled Students in Course           │\n";
        std::cout << "  │  0. Back                                       │\n";
        std::cout << "  └───────────────────────────────────────────────┘\n";
        std::cout << "  Choice: ";
        std::cin >> choice;

        char roll[MAX_FIELD], code[MAX_FIELD], sem[MAX_FIELD];

        if (choice == 0) break;
        else if (choice == 1) {
            Course c;
            std::cout << "  Code: ";    std::cin >> c.code;
            std::cout << "  Title: ";   readLine(c.title, MAX_FIELD);
            std::cout << "  Credits: "; std::cin >> c.credits;
            std::cout << "  Seats: ";   std::cin >> c.seats;
            std::cout << "  Prereq (course code or NONE): "; std::cin >> c.prereq;
            addCourse(c);
            pause();
        }
        else if (choice == 2) {
            Table t = readTXT(CRS_FILE);
            printCourseHeader();
            for (int r=0;r<t.rows;r++) { Course c = rowToCourse(t,r); printCourse(c); }
            pause();
        }
        else if (choice == 3) {
            std::cout << "  Student Roll: "; std::cin >> roll;
            std::cout << "  Course Code:  "; std::cin >> code;
            std::cout << "  Semester:     "; std::cin >> sem;
            EnrollResult res = enrollStudent(roll, code, sem);
            printEnrollResult(res);
            pause();
        }
        else if (choice == 4) {
            std::cout << "  Roll: ";     std::cin >> roll;
            std::cout << "  Course:  "; std::cin >> code;
            std::cout << "  Semester:"; std::cin >> sem;
            dropCourse(roll, code, sem);
            pause();
        }
        else if (choice == 5) {
            std::cout << "  Roll: "; std::cin >> roll;
            std::cout << "  Semester: "; std::cin >> sem;
            std::cout << "  Credit load: " << getCreditLoad(roll, sem) << " hrs\n";
            pause();
        }
        else if (choice == 6) {
            std::cout << "  Course Code: "; std::cin >> code;
            std::cout << "  Semester:    "; std::cin >> sem;
            Student out[MAX_ROWS]; int n = listEnrolledStudents(code, sem, out, MAX_ROWS);
            printStudentHeader();
            for (int i=0;i<n;i++) printStudent(out[i]);
            std::cout << "  Total enrolled: " << n << "\n";
            pause();
        }
    }
}

// ── Attendance sub-menu ───────────────────────────────────────────────────────
static void menuAttendance() {
    int choice = 0;
    while (true) {
        clearScreen();
        std::cout << "  ┌─── ATTENDANCE MANAGEMENT ─────────────────────┐\n";
        std::cout << "  │  1. Mark Attendance (session)                  │\n";
        std::cout << "  │  2. View Attendance % for Student              │\n";
        std::cout << "  │  3. View Shortage List for Course              │\n";
        std::cout << "  │  4. Undo Last Session                          │\n";
        std::cout << "  │  5. Print Daily Sheet                          │\n";
        std::cout << "  │  0. Back                                       │\n";
        std::cout << "  └───────────────────────────────────────────────┘\n";
        std::cout << "  Choice: ";
        std::cin >> choice;

        char code[MAX_FIELD], sem[MAX_FIELD], date[MAX_FIELD], roll[MAX_FIELD];

        if (choice == 0) break;
        else if (choice == 1) {
            std::cout << "  Course Code: "; std::cin >> code;
            std::cout << "  Semester:    "; std::cin >> sem;
            std::cout << "  Date (DD-MM-YYYY): "; std::cin >> date;
            markAttendance(code, sem, date);
            pause();
        }
        else if (choice == 2) {
            std::cout << "  Roll: ";        std::cin >> roll;
            std::cout << "  Course Code: "; std::cin >> code;
            double pct = getAttendancePct(roll, code);
            std::cout << std::fixed << std::setprecision(1)
                      << "  Attendance: " << pct << "%"
                      << (pct < 75.0 ? "  [SHORTAGE]" : "  [OK]") << "\n";
            pause();
        }
        else if (choice == 3) {
            std::cout << "  Course Code: "; std::cin >> code;
            std::cout << "  Semester:    "; std::cin >> sem;
            Student out[MAX_ROWS]; double pcts[MAX_ROWS];
            int n = getShortageList(code, sem, out, MAX_ROWS, pcts);
            std::cout << "\n  Students with attendance < 75%:\n";
            std::cout << "  " << std::left << std::setw(14) << "Roll"
                      << std::setw(25) << "Name" << "Att%\n";
            std::cout << "  " << std::string(45,'-') << "\n";
            for (int i=0;i<n;i++) {
                std::cout << "  " << std::left << std::setw(14) << out[i].roll
                          << std::setw(25) << out[i].name
                          << std::fixed << std::setprecision(1) << pcts[i] << "%\n";
            }
            if (n==0) std::cout << "  No shortage students.\n";
            pause();
        }
        else if (choice == 4) {
            std::cout << "  Course Code: "; std::cin >> code;
            std::cout << "  Date (DD-MM-YYYY): "; std::cin >> date;
            undoLastSession(code, date);
            pause();
        }
        else if (choice == 5) {
            std::cout << "  Course Code: ";     std::cin >> code;
            std::cout << "  Date (DD-MM-YYYY): "; std::cin >> date;
            printDailySheet(code, date);
            pause();
        }
    }
}

// ── Grades sub-menu ───────────────────────────────────────────────────────────
static void menuGrades() {
    int choice = 0;
    while (true) {
        clearScreen();
        std::cout << "  ┌─── GRADE MANAGEMENT ──────────────────────────┐\n";
        std::cout << "  │  1. Enter Marks for Student                    │\n";
        std::cout << "  │  2. View Student Semester Result               │\n";
        std::cout << "  │  3. View Class Statistics for Course           │\n";
        std::cout << "  │  4. Apply Attendance Penalty                   │\n";
        std::cout << "  │  5. Compute Semester GPA                       │\n";
        std::cout << "  │  0. Back                                       │\n";
        std::cout << "  └───────────────────────────────────────────────┘\n";
        std::cout << "  Choice: ";
        std::cin >> choice;

        char roll[MAX_FIELD], code[MAX_FIELD], sem[MAX_FIELD];

        if (choice == 0) break;
        else if (choice == 1) {
            std::cout << "  Roll:        "; std::cin >> roll;
            std::cout << "  Course Code: "; std::cin >> code;
            std::cout << "  Semester:    "; std::cin >> sem;
            enterMarks(roll, code, sem);
            pause();
        }
        else if (choice == 2) {
            std::cout << "  Roll:     "; std::cin >> roll;
            std::cout << "  Semester: "; std::cin >> sem;
            printSemesterResult(roll, sem);
            pause();
        }
        else if (choice == 3) {
            std::cout << "  Course Code: "; std::cin >> code;
            std::cout << "  Semester:    "; std::cin >> sem;
            Stats s = computeClassStats(code, sem);
            std::cout << "\n  Class Statistics for " << code << " (" << sem << "):\n";
            std::cout << std::fixed << std::setprecision(2);
            std::cout << "  Highest: " << s.highest << "\n";
            std::cout << "  Lowest:  " << s.lowest  << "\n";
            std::cout << "  Mean:    " << s.mean    << "\n";
            std::cout << "  Median:  " << s.median  << "\n";
            pause();
        }
        else if (choice == 4) {
            std::cout << "  Roll:        "; std::cin >> roll;
            std::cout << "  Course Code: "; std::cin >> code;
            std::cout << "  Semester:    "; std::cin >> sem;
            applyAttendancePenalty(roll, code, sem);
            pause();
        }
        else if (choice == 5) {
            std::cout << "  Roll:     "; std::cin >> roll;
            std::cout << "  Semester: "; std::cin >> sem;
            double gpa = computeGPA(roll, sem);
            std::cout << std::fixed << std::setprecision(2) << "  Semester GPA: " << gpa << "\n";
            pause();
        }
    }
}

// ── Fees sub-menu ─────────────────────────────────────────────────────────────
static void menuFees() {
    int choice = 0;
    while (true) {
        clearScreen();
        std::cout << "  ┌─── FEE MANAGEMENT ────────────────────────────┐\n";
        std::cout << "  │  1. Add Fee Record                             │\n";
        std::cout << "  │  2. Record Payment                             │\n";
        std::cout << "  │  3. Generate Receipt                           │\n";
        std::cout << "  │  4. Compute Late Fine                          │\n";
        std::cout << "  │  5. List All Fee Records                       │\n";
        std::cout << "  │  0. Back                                       │\n";
        std::cout << "  └───────────────────────────────────────────────┘\n";
        std::cout << "  Choice: ";
        std::cin >> choice;

        char roll[MAX_FIELD], sem[MAX_FIELD], date[MAX_FIELD];

        if (choice == 0) break;
        else if (choice == 1) {
            FeeRecord f;
            std::cout << "  Roll:            "; std::cin >> f.roll;
            std::cout << "  Semester:        "; std::cin >> f.semester;
            std::cout << "  Amount Due:      "; std::cin >> f.amountDue;
            safeCopy(f.amountPaid, "0.00");
            std::cout << "  Due Date (DD-MM-YYYY): "; std::cin >> f.dueDate;
            safeCopy(f.paidDate, "UNPAID");
            addFeeRecord(f);
            pause();
        }
        else if (choice == 2) {
            std::cout << "  Roll:              "; std::cin >> roll;
            std::cout << "  Semester:          "; std::cin >> sem;
            double amt; std::cout << "  Payment Amount:    "; std::cin >> amt;
            std::cout << "  Payment Date (DD-MM-YYYY): "; std::cin >> date;
            recordPayment(roll, sem, amt, date);
            pause();
        }
        else if (choice == 3) {
            std::cout << "  Roll:     "; std::cin >> roll;
            std::cout << "  Semester: "; std::cin >> sem;
            generateReceipt(roll, sem);
            pause();
        }
        else if (choice == 4) {
            std::cout << "  Roll:     "; std::cin >> roll;
            std::cout << "  Semester: "; std::cin >> sem;
            double fine = computeLateFine(roll, sem);
            std::cout << std::fixed << std::setprecision(2) << "  Late Fine: Rs. " << fine << "\n";
            pause();
        }
        else if (choice == 5) {
            Table t = readTXT(FEE_FILE);
            printFeeHeader();
            for (int r=0;r<t.rows;r++) { FeeRecord f=rowToFee(t,r); printFeeRecord(f); }
            pause();
        }
    }
}

// ── Reports sub-menu ──────────────────────────────────────────────────────────
static void menuReports() {
    int choice = 0;
    while (true) {
        clearScreen();
        std::cout << "  ┌─── REPORTS ───────────────────────────────────┐\n";
        std::cout << "  │  1. Merit List                                 │\n";
        std::cout << "  │  2. Attendance Defaulters                      │\n";
        std::cout << "  │  3. Fee Defaulters                             │\n";
        std::cout << "  │  4. Semester Results (All Students)            │\n";
        std::cout << "  │  5. Department Summary                         │\n";
        std::cout << "  │  6. Export Report to File                      │\n";
        std::cout << "  │  0. Back                                       │\n";
        std::cout << "  └───────────────────────────────────────────────┘\n";
        std::cout << "  Choice: ";
        std::cin >> choice;

        char sem[MAX_FIELD];

        if (choice == 0) break;
        else if (choice == 1) { printMeritList(); pause(); }
        else if (choice == 2) {
            std::cout << "  Semester: "; std::cin >> sem;
            printAttendanceDefaulters(sem);
            pause();
        }
        else if (choice == 3) { printFeeDefaulters(); pause(); }
        else if (choice == 4) {
            std::cout << "  Semester: "; std::cin >> sem;
            printSemesterResultAll(sem);
            pause();
        }
        else if (choice == 5) { printDepartmentSummary(); pause(); }
        else if (choice == 6) {
            std::cout << "  Export:\n";
            std::cout << "    1=Merit List\n";
            std::cout << "    2=Attendance Defaulters\n";
            std::cout << "    3=Fee Defaulters\n";
            std::cout << "    4=Department Summary\n";
            int rt; std::cout << "  Choice: "; std::cin >> rt;
            sem[0]='\0';
            if (rt==2) { std::cout << "  Semester: "; std::cin >> sem; }
            exportReportToFile(rt, sem);
            pause();
        }
    }
}

// ============================================================================
//  MAIN — 3-LEVEL NESTED MENU
// ============================================================================
int main() {
    #ifdef _WIN32
    system("chcp 65001 > nul");
    #endif

    printBanner();
    std::cout << "  Initializing data files...\n";

    // Ensure all data files exist with headers
    auto ensureFile = [](const char* fname, const char* header) {
        std::ifstream test(fname);
        if (!test.good()) {
            std::ofstream f(fname);
            f << header << "\n";
            f.close();
            std::cout << "  Created: " << fname << "\n";
        }
    };
    ensureFile(STU_FILE,  STU_HEADER);
    ensureFile(CRS_FILE,  CRS_HEADER);
    ensureFile(ENR_FILE,  ENR_HEADER);
    ensureFile(ATT_FILE,  ATT_HEADER);
    ensureFile(FEE_FILE,  FEE_HEADER);
    ensureFile("grades.txt", GRD_HEADER);

    std::cout << "  [Ready]\n\n";

    int choice = -1;
    while (choice != 0) {
        clearScreen();
        printBanner();
        std::cout << "  ┌─── MAIN MENU ──────────────────────────────────┐\n";
        std::cout << "  │  1.  Student Management                        │\n";
        std::cout << "  │  2.  Course & Enrollment                       │\n";
        std::cout << "  │  3.  Attendance                                │\n";
        std::cout << "  │  4.  Grades                                    │\n";
        std::cout << "  │  5.  Fee Tracker                               │\n";
        std::cout << "  │  6.  Reports                                   │\n";
        std::cout << "  │  0.  Exit                                      │\n";
        std::cout << "  └────────────────────────────────────────────────┘\n";
        std::cout << "  Choice: ";
        std::cin >> choice;

        switch (choice) {
            case 1: menuStudents();  break;
            case 2: menuCourses();   break;
            case 3: menuAttendance();break;
            case 4: menuGrades();    break;
            case 5: menuFees();      break;
            case 6: menuReports();   break;
            case 0:
                std::cout << "\n  Goodbye!\n\n";
                break;
            default:
                std::cout << "  [Invalid option]\n";
                pause();
        }
    }
    return 0;
}