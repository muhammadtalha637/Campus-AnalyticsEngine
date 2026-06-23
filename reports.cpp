#include "reports.h"
#include "course_ops.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstring>

static double myAtof2(const char* s) {
    double val=0.0; bool dot=false; double frac=1.0;
    for (int i=0; s[i]; i++) {
        if(s[i]=='.'){ dot=true; }
        else if(s[i]>='0'&&s[i]<='9'){
            if(!dot) val=val*10+(s[i]-'0');
            else { frac/=10.0; val+=(s[i]-'0')*frac; }
        }
    }
    return val;
}

// ── printMeritList ────────────────────────────────────────────────────────────
void printMeritList() {
    int n=0;
    Student* stus = listActiveStudents(&n);
    if (n==0) { std::cout << "No active students.\n"; return; }

    // Sort by CGPA descending (selection sort)
    for (int i=0;i<n-1;i++) {
        int maxIdx=i;
        for (int j=i+1;j<n;j++) {
            if (myAtof2(stus[j].cgpa) > myAtof2(stus[maxIdx].cgpa))
                maxIdx=j;
        }
        if (maxIdx!=i) { Student t=stus[i]; stus[i]=stus[maxIdx]; stus[maxIdx]=t; }
    }

    std::cout << "\n" << std::string(70,'=') << "\n";
    std::cout << "                        MERIT LIST\n";
    std::cout << std::string(70,'=') << "\n";
    std::cout << std::left << std::setw(6) << "Rank"
              << std::setw(14) << "Roll"
              << std::setw(25) << "Name"
              << std::setw(10) << "Dept"
              << std::setw(8)  << "CGPA" << "\n";
    std::cout << std::string(63,'-') << "\n";
    for (int i=0;i<n;i++) {
        std::cout << std::left << std::setw(6) << (i+1)
                  << std::setw(14) << stus[i].roll
                  << std::setw(25) << stus[i].name
                  << std::setw(10) << stus[i].dept
                  << std::setw(8)  << stus[i].cgpa << "\n";
    }
    std::cout << std::string(70,'=') << "\n";
}

// ── printAttendanceDefaulters ─────────────────────────────────────────────────
void printAttendanceDefaulters(const char* semester) {
    Table enr = readTXT(ENR_FILE);
    std::cout << "\n" << std::string(65,'=') << "\n";
    std::cout << "               ATTENDANCE DEFAULTERS (< 75%)\n";
    std::cout << std::string(65,'=') << "\n";
    std::cout << std::left << std::setw(14) << "Roll"
              << std::setw(25) << "Name"
              << std::setw(12) << "Course"
              << std::setw(8)  << "Att%" << "\n";
    std::cout << std::string(59,'-') << "\n";

    bool any = false;
    for (int r=0; r<enr.rows; r++) {
        if (!strEqCI(enr.data[r][2], semester)) continue;
        if (!strEqCI(enr.data[r][3], "enrolled")) continue;
        const char* roll   = enr.data[r][0];
        const char* course = enr.data[r][1];
        double pct = getAttendancePct(roll, course);
        if (pct < 75.0) {
            Student stu = searchByRoll(roll);
            std::cout << std::left << std::setw(14) << roll
                      << std::setw(25) << stu.name
                      << std::setw(12) << course
                      << std::fixed << std::setprecision(1) << pct << "%\n";
            any = true;
        }
    }
    if (!any) std::cout << "  No defaulters found.\n";
    std::cout << std::string(65,'=') << "\n";
}

// ── printFeeDefaulters ────────────────────────────────────────────────────────
void printFeeDefaulters() {
    FeeRecord defs[MAX_ROWS];
    int n = getDefaulters(defs, MAX_ROWS);

    std::cout << "\n" << std::string(70,'=') << "\n";
    std::cout << "                    FEE DEFAULTERS\n";
    std::cout << std::string(70,'=') << "\n";
    std::cout << std::left << std::setw(14) << "Roll"
              << std::setw(20) << "Name"
              << std::setw(12) << "Semester"
              << std::setw(12) << "Outstanding"
              << std::setw(10) << "Wks Overdue" << "\n";
    std::cout << std::string(68,'-') << "\n";

    if (n==0) { std::cout << "  No fee defaulters.\n"; }
    for (int i=0;i<n;i++) {
        Student stu = searchByRoll(defs[i].roll);
        double due  = myAtof2(defs[i].amountDue);
        double paid = myAtof2(defs[i].amountPaid);
        double bal  = due - paid;
        int weeks   = 0;
        const char* pd = defs[i].paidDate;
        if (!strEqCI(pd,"UNPAID") && pd[0]!='\0') {
            int days = daysBetween(defs[i].dueDate, pd);
            if (days > 0) weeks = days/7;
        }
        std::cout << std::left << std::setw(14) << defs[i].roll
                  << std::setw(20) << stu.name
                  << std::setw(12) << defs[i].semester
                  << std::fixed << std::setprecision(2) << std::setw(12) << bal
                  << std::setw(10) << weeks << "\n";
    }
    std::cout << std::string(70,'=') << "\n";
}

// ── printSemesterResultAll ────────────────────────────────────────────────────
void printSemesterResultAll(const char* semester) {
    int n=0;
    Student* stus = listActiveStudents(&n);
    for (int i=0;i<n;i++) {
        printSemesterResult(stus[i].roll, semester);
    }
}

// ── printDepartmentSummary ────────────────────────────────────────────────────
void printDepartmentSummary() {
    int n=0;
    Student* stus = listActiveStudents(&n);

    // Collect unique departments using parallel arrays
    char depts[20][MAX_FIELD];
    int  deptCount[20]   = {};
    double deptCGPA[20]  = {};
    int  deptPass[20]    = {};
    int  nd = 0;

    for (int i=0;i<n;i++) {
        // find dept index
        int di = -1;
        for (int d=0;d<nd;d++) {
            if (strEqCI(depts[d], stus[i].dept)) { di=d; break; }
        }
        if (di == -1) {
            di = nd++;
            safeCopy(depts[di], stus[i].dept);
            deptCount[di]=0; deptCGPA[di]=0.0; deptPass[di]=0;
        }
        double cgpa = myAtof2(stus[i].cgpa);
        deptCount[di]++;
        deptCGPA[di] += cgpa;
        if (cgpa >= 2.0) deptPass[di]++;
    }

    std::cout << "\n" << std::string(65,'=') << "\n";
    std::cout << "               DEPARTMENT SUMMARY\n";
    std::cout << std::string(65,'=') << "\n";
    std::cout << std::left << std::setw(15) << "Department"
              << std::setw(10) << "Students"
              << std::setw(12) << "Avg CGPA"
              << std::setw(12) << "Pass Rate" << "\n";
    std::cout << std::string(49,'-') << "\n";
    for (int d=0;d<nd;d++) {
        double avg = (deptCount[d]>0) ? deptCGPA[d]/deptCount[d] : 0.0;
        double pr  = (deptCount[d]>0) ? (double)deptPass[d]/deptCount[d]*100.0 : 0.0;
        std::cout << std::left << std::setw(15) << depts[d]
                  << std::setw(10) << deptCount[d]
                  << std::fixed << std::setprecision(2) << std::setw(12) << avg
                  << std::setprecision(1) << pr << "%\n";
    }
    std::cout << std::string(65,'=') << "\n";
}

// ── exportReportToFile ────────────────────────────────────────────────────────
void exportReportToFile(int reportType, const char* semester) {
    char filename[64];
    if (reportType==1) safeCopy(filename,"report_merit.txt");
    else if (reportType==2) safeCopy(filename,"report_attendance.txt");
    else if (reportType==3) safeCopy(filename,"report_fees.txt");
    else safeCopy(filename,"report_department.txt");

    // Redirect cout to file
    std::ofstream outFile(filename);
    if (!outFile.is_open()) { std::cout << "[ERROR] Cannot create report file.\n"; return; }

    std::streambuf* coutBuf = std::cout.rdbuf();
    std::cout.rdbuf(outFile.rdbuf());

    if (reportType==1)      printMeritList();
    else if (reportType==2) printAttendanceDefaulters(semester);
    else if (reportType==3) printFeeDefaulters();
    else                    printDepartmentSummary();

    std::cout.rdbuf(coutBuf);
    outFile.close();
    std::cout << "[OK] Report saved to " << filename << "\n";
}
