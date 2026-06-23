#ifndef REPORTS_H
#define REPORTS_H

#include "filehandler.h"
#include "grades.h"
#include "attendance.h"
#include "fee_tracker.h"

// Print merit list (all active students sorted by CGPA desc)
void printMeritList();

// Print students with any course attendance < 75%
void printAttendanceDefaulters(const char* semester);

// Print fee defaulters with outstanding amount and weeks overdue
void printFeeDefaulters();

// Print full semester result sheet for all students in a semester
void printSemesterResultAll(const char* semester);

// Group students by dept; show count, avg CGPA, pass rate
void printDepartmentSummary();

// Export a chosen report to a .txt file
// reportType: 1=merit, 2=attendance, 3=fee, 4=dept
void exportReportToFile(int reportType, const char* semester);

#endif
