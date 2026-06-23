#ifndef STUDENT_OPS_H
#define STUDENT_OPS_H

#include "filehandler.h"

// students.txt columns
// 0:roll  1:name  2:dept  3:cgpa  4:status
#define STU_FILE "students.txt"
#define STU_HEADER "roll,name,dept,cgpa,status"
#define STU_COLS 5

struct Student {
    char roll[MAX_FIELD];
    char name[MAX_FIELD];
    char dept[MAX_FIELD];
    char cgpa[MAX_FIELD];   // stored as string; parse to double when needed
    char status[MAX_FIELD]; // active / inactive
};

// Validate roll format BSAI-YY-XXX
bool  validateRoll(const char* roll);

// Add a new student (validates + appends)
bool  addStudent(const Student& s);

// Return Student by roll; empty roll means not found
Student searchByRoll(const char* roll);

// Fill out[] with all students whose name contains substring; return count
int   searchByName(const char* substr, Student out[], int maxOut);

// Update a single field (not roll) for a student
bool  updateStudent(const char* roll, int fieldIndex, const char* newValue);

// Soft-delete: set status = inactive
bool  softDelete(const char* roll);

// Return all active students sorted by roll (selection sort); count in *n
Student* listActiveStudents(int* n);

// Print one student row to console
void  printStudent(const Student& s);

// Print table header
void  printStudentHeader();

// Parse Table row -> Student
Student rowToStudent(const Table& t, int row);

#endif
