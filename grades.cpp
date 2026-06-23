#include "grades.h"
#include "course_ops.h"
#include <iostream>
#include <iomanip>
#include <cstring>

// simple atof
static double myAtof(const char* s) {
    double val = 0.0; bool dot = false; double frac = 1.0;
    for (int i = 0; s[i]; i++) {
        if (s[i]=='.') { dot = true; }
        else if (s[i]>='0' && s[i]<='9') {
            if (!dot) val = val*10 + (s[i]-'0');
            else { frac/=10.0; val += (s[i]-'0')*frac; }
        }
    }
    return val;
}

GradeEntry rowToGrade(const Table& t, int row) {
    GradeEntry g;
    safeCopy(g.roll,        t.data[row][0]);
    safeCopy(g.courseCode,  t.data[row][1]);
    safeCopy(g.semester,    t.data[row][2]);
    g.weightedTotal = myAtof(t.data[row][3]);
    g.gpaPoints     = myAtof(t.data[row][4]);
    safeCopy(g.letterGrade, t.data[row][5]);
    return g;
}

// ── bestThreeOfFive ────────────────────────────────────────────────────────────
double bestThreeOfFive(double scores[], int n) {
    if (n <= 0) return 0.0;
    if (n < 3) {
        double sum = 0.0;
        for (int i = 0; i < n; i++) sum += scores[i];
        return sum / n;
    }
    // Find and exclude 2 lowest using accumulator loop
    int ex1 = 0, ex2 = 1;
    if (scores[ex2] < scores[ex1]) { int t=ex1; ex1=ex2; ex2=t; }
    for (int i = 2; i < n; i++) {
        if (scores[i] < scores[ex1]) { ex2=ex1; ex1=i; }
        else if (scores[i] < scores[ex2]) { ex2=i; }
    }
    double sum = 0.0; int cnt = 0;
    for (int i = 0; i < n; i++) {
        if (i != ex1 && i != ex2) { sum += scores[i]; cnt++; }
    }
    return cnt > 0 ? sum / cnt : 0.0;
}

// ── computeWeightedTotal ──────────────────────────────────────────────────────
double computeWeightedTotal(double quiz, double asgn, double mid, double final_) {
    return quiz*0.10 + asgn*0.10 + mid*0.30 + final_*0.50;
}

// ── getLetterGrade ────────────────────────────────────────────────────────────
const char* getLetterGrade(double mark) {
    if (mark >= 85) return "A";
    if (mark >= 80) return "B+";
    if (mark >= 70) return "B";
    if (mark >= 65) return "C+";
    if (mark >= 60) return "C";
    if (mark >= 50) return "D";
    return "F";
}

// ── letterToGPA ───────────────────────────────────────────────────────────────
double letterToGPA(const char* letter) {
    if (strEqCI(letter,"A"))  return 4.0;
    if (strEqCI(letter,"B+")) return 3.5;
    if (strEqCI(letter,"B"))  return 3.0;
    if (strEqCI(letter,"C+")) return 2.5;
    if (strEqCI(letter,"C"))  return 2.0;
    if (strEqCI(letter,"D"))  return 1.0;
    return 0.0; // F
}

// ── enterMarks ────────────────────────────────────────────────────────────────
void enterMarks(const char* roll, const char* courseCode, const char* semester) {
    std::cout << "\n--- Enter Marks for " << roll << " | " << courseCode << " | " << semester << " ---\n";

    // Quizzes (up to 5)
    int numQ = 0;
    std::cout << "How many quiz scores? (1-5): ";
    std::cin >> numQ;
    if (numQ < 1) numQ = 1;
    if (numQ > 5) numQ = 5;

    double quizScores[5] = {0,0,0,0,0};
    for (int i = 0; i < numQ; i++) {
        std::cout << "  Quiz " << (i+1) << " (0-100): ";
        std::cin >> quizScores[i];
        if (quizScores[i]<0) quizScores[i]=0;
        if (quizScores[i]>100) quizScores[i]=100;
    }
    double quizAvg = bestThreeOfFive(quizScores, numQ);

    // Assignments
    double asgn = 0.0;
    std::cout << "Assignment average (0-100): ";
    std::cin >> asgn;
    if (asgn<0) asgn=0;
    if (asgn>100) asgn=100;

    double mid = 0.0;
    std::cout << "Mid-term marks (0-40), will be scaled to 100: ";
    std::cin >> mid;
    if (mid<0) mid=0;
    if (mid>40) mid=40;
    double midPct = (mid/40.0)*100.0;

    double final_ = 0.0;
    std::cout << "Final exam marks (0-60), will be scaled to 100: ";
    std::cin >> final_;
    if (final_<0) final_=0;
    if (final_>60) final_=60;
    double finalPct = (final_/60.0)*100.0;

    double total = computeWeightedTotal(quizAvg, asgn, midPct, finalPct);
    const char* letter = getLetterGrade(total);
    double gpaPoints   = letterToGPA(letter);

    // Apply attendance penalty
    double pct = getAttendancePct(roll, courseCode);
    if (pct < 75.0) {
        std::cout << "[WARNING] Attendance " << std::fixed << std::setprecision(1) << pct
                  << "% < 75%. Grade overridden to F.\n";
        letter    = "F";
        gpaPoints = 0.0;
    }

    // Convert doubles to strings
    char totalStr[32], gpaStr[32];
    // manual sprintf-like
    totalStr[0]='\0'; gpaStr[0]='\0';
    // write total
    {
        int ip = (int)total;
        double fp = total - ip;
        int fpd = (int)(fp * 100 + 0.5);
        char tmp[32]; int ti2 = 0;
        if (ip == 0) { tmp[ti2++]='0'; }
        else { int v=ip; char rev[16]; int ri=0;
               while(v>0){rev[ri++]=(char)('0'+v%10);v/=10;}
               for(int k=ri-1;k>=0;k--) tmp[ti2++]=rev[k]; }
        tmp[ti2++]='.';
        tmp[ti2++]=(char)('0'+fpd/10);
        tmp[ti2++]=(char)('0'+fpd%10);
        tmp[ti2]='\0';
        safeCopy(totalStr, tmp);
    }
    {
        int ip = (int)gpaPoints;
        double fp = gpaPoints - ip;
        int fpd = (int)(fp * 10 + 0.5);
        char tmp[16]; int ti2=0;
        tmp[ti2++]=(char)('0'+ip);
        tmp[ti2++]='.';
        tmp[ti2++]=(char)('0'+fpd);
        tmp[ti2]='\0';
        safeCopy(gpaStr, tmp);
    }

    // Check if record already exists → update
    Table g = readTXT(GRD_FILE);
    bool found = false;
    for (int r = 0; r < g.rows; r++) {
        if (strEqCI(g.data[r][0], roll) &&
            strEqCI(g.data[r][1], courseCode) &&
            strEqCI(g.data[r][2], semester)) {
            safeCopy(g.data[r][3], totalStr);
            safeCopy(g.data[r][4], gpaStr);
            safeCopy(g.data[r][5], letter);
            found = true;
        }
    }
    if (found) {
        writeTXT(GRD_FILE, GRD_HEADER, g);
    } else {
        const char* fields[GRD_COLS] = { roll, courseCode, semester, totalStr, gpaStr, letter };
        char row[MAX_LINE]; row[0]='\0';
        buildRow(row, fields, GRD_COLS);
        appendTXT(GRD_FILE, row);
    }

    std::cout << "\nResult: " << total << "% | " << letter << " | GPA: " << gpaPoints << "\n";
}

// ── computeGPA ────────────────────────────────────────────────────────────────
double computeGPA(const char* roll, const char* semester) {
    Table g   = readTXT(GRD_FILE);
    Table crs = readTXT(CRS_FILE);
    double wsum = 0.0; int totalCredits = 0;
    for (int r = 0; r < g.rows; r++) {
        if (strEqCI(g.data[r][0], roll) && strEqCI(g.data[r][2], semester)) {
            int cr = findRow(crs, 0, g.data[r][1]);
            int credits = 3; // default
            if (cr != -1) {
                credits = 0;
                for (int k = 0; crs.data[cr][2][k]; k++)
                    if (crs.data[cr][2][k]>='0'&&crs.data[cr][2][k]<='9')
                        credits = credits*10+(crs.data[cr][2][k]-'0');
            }
            double gpaPoints = myAtof(g.data[r][4]);
            wsum += gpaPoints * credits;
            totalCredits += credits;
        }
    }
    return totalCredits > 0 ? wsum / totalCredits : 0.0;
}

// ── computeClassStats ─────────────────────────────────────────────────────────
Stats computeClassStats(const char* courseCode, const char* semester) {
    Stats s = {0.0, 100.0, 0.0, 0.0};
    Table g = readTXT(GRD_FILE);
    double vals[MAX_ROWS]; int n = 0;
    for (int r = 0; r < g.rows; r++) {
        if (strEqCI(g.data[r][1], courseCode) && strEqCI(g.data[r][2], semester)) {
            double v = myAtof(g.data[r][3]);
            vals[n++] = v;
            if (v > s.highest) s.highest = v;
            if (v < s.lowest)  s.lowest  = v;
            s.mean += v;
        }
    }
    if (n == 0) { s.lowest=0; return s; }
    s.mean /= n;
    // Bubble sort for median
    for (int i = 0; i < n-1; i++)
        for (int j = 0; j < n-i-1; j++)
            if (vals[j] > vals[j+1]) { double t=vals[j]; vals[j]=vals[j+1]; vals[j+1]=t; }
    s.median = (n%2==0) ? (vals[n/2-1]+vals[n/2])/2.0 : vals[n/2];
    return s;
}

// ── applyAttendancePenalty ────────────────────────────────────────────────────
void applyAttendancePenalty(const char* roll, const char* courseCode, const char* semester) {
    double pct = getAttendancePct(roll, courseCode);
    if (pct >= 75.0) return;
    Table g = readTXT(GRD_FILE);
    for (int r = 0; r < g.rows; r++) {
        if (strEqCI(g.data[r][0],roll) && strEqCI(g.data[r][1],courseCode) && strEqCI(g.data[r][2],semester)) {
            safeCopy(g.data[r][5], "F");
            safeCopy(g.data[r][4], "0.0");
        }
    }
    writeTXT(GRD_FILE, GRD_HEADER, g);
    std::cout << "[OK] Attendance penalty applied to " << roll << " in " << courseCode << ".\n";
}

// ── printSemesterResult ───────────────────────────────────────────────────────
void printSemesterResult(const char* roll, const char* semester) {
    Student stu = searchByRoll(roll);
    std::cout << "\n" << std::string(60,'=') << "\n";
    std::cout << "  SEMESTER RESULT SHEET\n";
    std::cout << "  Student : " << stu.name << " (" << roll << ")\n";
    std::cout << "  Semester: " << semester << "\n";
    std::cout << std::string(60,'=') << "\n";
    std::cout << std::left << std::setw(12) << "Course"
              << std::setw(8)  << "Total%"
              << std::setw(6)  << "Grade"
              << std::setw(8)  << "GPA Pts"
              << std::setw(10) << "Att%"
              << "\n" << std::string(44,'-') << "\n";

    Table g = readTXT(GRD_FILE);
    for (int r = 0; r < g.rows; r++) {
        if (strEqCI(g.data[r][0],roll) && strEqCI(g.data[r][2],semester)) {
            double pct = getAttendancePct(roll, g.data[r][1]);
            std::cout << std::left << std::setw(12) << g.data[r][1]
                      << std::setw(8)  << g.data[r][3]
                      << std::setw(6)  << g.data[r][5]
                      << std::setw(8)  << g.data[r][4]
                      << std::fixed << std::setprecision(1) << pct << "%\n";
        }
    }
    double gpa = computeGPA(roll, semester);
    std::cout << std::string(44,'-') << "\n";
    std::cout << "  Semester GPA: " << std::fixed << std::setprecision(2) << gpa << "\n";
    std::cout << std::string(60,'=') << "\n";
}
