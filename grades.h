#ifndef GRADES_H
#define GRADES_H

#include "filehandler.h"
#include "student_ops.h"
#include "attendance.h"

// grades.txt columns
// 0:roll  1:course_code  2:semester  3:weighted_total  4:gpa_points  5:letter_grade
#define GRD_FILE   "grades.txt"
#define GRD_HEADER "roll,course_code,semester,weighted_total,gpa_points,letter_grade"
#define GRD_COLS   6

struct Stats {
    double highest;
    double lowest;
    double mean;
    double median;
};

struct GradeEntry {
    char   roll[MAX_FIELD];
    char   courseCode[MAX_FIELD];
    char   semester[MAX_FIELD];
    double weightedTotal;
    double gpaPoints;
    char   letterGrade[4];
};

// Enter quiz/assignment/mid/final marks for roll+course+semester
void   enterMarks(const char* roll, const char* courseCode, const char* semester);

// Best 3 of 5 quiz scores (no sort); returns average
double bestThreeOfFive(double scores[], int n);

// Compute weighted total: quiz*0.10 + asgn*0.10 + mid*0.30 + final*0.50
double computeWeightedTotal(double quiz, double asgn, double mid, double final_);

// Map numeric mark to letter grade
const char* getLetterGrade(double mark);

// GPA points from letter grade
double letterToGPA(const char* letter);

// Credit-weighted semester GPA for a student
double computeGPA(const char* roll, const char* semester);

// Class statistics for a course+semester
Stats  computeClassStats(const char* courseCode, const char* semester);

// Apply attendance penalty: if pct < 75, force grade to F
void   applyAttendancePenalty(const char* roll, const char* courseCode, const char* semester);

// Print semester result for a student
void   printSemesterResult(const char* roll, const char* semester);

// Row converter
GradeEntry rowToGrade(const Table& t, int row);

#endif
