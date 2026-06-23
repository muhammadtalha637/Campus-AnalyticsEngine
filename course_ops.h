#ifndef COURSE_OPS_H
#define COURSE_OPS_H

#include "filehandler.h"
#include "student_ops.h"

// courses.txt columns
// 0:code  1:title  2:credits  3:seats  4:prereq
#define CRS_FILE  "courses.txt"
#define CRS_HEADER "code,title,credits,seats,prereq"
#define CRS_COLS 5

// enrollments.txt columns
// 0:roll  1:course_code  2:semester  3:status
#define ENR_FILE  "enrollments.txt"
#define ENR_HEADER "roll,course_code,semester,status"
#define ENR_COLS 4

struct Course {
    char code[MAX_FIELD];
    char title[MAX_FIELD];
    char credits[MAX_FIELD]; // store as string, parse when needed
    char seats[MAX_FIELD];
    char prereq[MAX_FIELD];  // course code or NONE
};

struct Enrollment {
    char roll[MAX_FIELD];
    char courseCode[MAX_FIELD];
    char semester[MAX_FIELD];
    char status[MAX_FIELD]; // enrolled / dropped
};

enum EnrollResult {
    ENROLL_OK = 0,
    ENROLL_STUDENT_NOT_FOUND,
    ENROLL_STUDENT_INACTIVE,
    ENROLL_COURSE_NOT_FOUND,
    ENROLL_NO_SEATS,
    ENROLL_ALREADY_ENROLLED,
    ENROLL_CREDIT_OVERLOAD,
    ENROLL_PREREQ_NOT_MET
};

// Enroll student in a course
EnrollResult enrollStudent(const char* roll, const char* courseCode, const char* semester);

// Drop a course (only if no attendance exists)
bool  dropCourse(const char* roll, const char* courseCode, const char* semester);

// Sum credit hours of active enrollments for a semester
int   getCreditLoad(const char* roll, const char* semester);

// Check prerequisite
bool  checkPrerequisite(const char* roll, const char* courseCode);

// List active enrolled students for a course
int   listEnrolledStudents(const char* courseCode, const char* semester, Student out[], int maxOut);

// Helper: find a course by code
Course findCourse(const char* code);

// Helper: count enrolled (non-dropped) students in a course for a semester
int   countEnrolled(const char* courseCode, const char* semester);

// Print enrollment result message
void  printEnrollResult(EnrollResult r);

// Print course row
void  printCourse(const Course& c);
void  printCourseHeader();

// Row converters
Course     rowToCourse(const Table& t, int row);
Enrollment rowToEnrollment(const Table& t, int row);

// Add a new course
bool addCourse(const Course& c);

#endif
