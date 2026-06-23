#ifndef FEE_TRACKER_H
#define FEE_TRACKER_H

#include "filehandler.h"
#include "student_ops.h"

// fees.txt columns
// 0:roll  1:semester  2:amount_due  3:amount_paid  4:due_date  5:paid_date
#define FEE_FILE   "fees.txt"
#define FEE_HEADER "roll,semester,amount_due,amount_paid,due_date,paid_date"
#define FEE_COLS   6

struct FeeRecord {
    char roll[MAX_FIELD];
    char semester[MAX_FIELD];
    char amountDue[MAX_FIELD];
    char amountPaid[MAX_FIELD];
    char dueDate[MAX_FIELD];    // DD-MM-YYYY
    char paidDate[MAX_FIELD];   // DD-MM-YYYY or UNPAID
};

// Validate DD-MM-YYYY format (string checks only, no ctime)
bool   validateDate(const char* date);

// Record a payment for roll+semester
bool   recordPayment(const char* roll, const char* semester, double amount, const char* paidDate);

// Compute late fine: 2% per complete week overdue
double computeLateFine(const char* roll, const char* semester);

// Calculate days between two DD-MM-YYYY dates (manual month-length array)
int    daysBetween(const char* d1, const char* d2);

// Generate and print a formatted receipt
void   generateReceipt(const char* roll, const char* semester);

// Return fee defaulters (balance>0, past due) sorted by outstanding amount (bubble sort)
int    getDefaulters(FeeRecord out[], int maxOut);

// Add a new fee record
bool   addFeeRecord(const FeeRecord& f);

// Print fee record header
void   printFeeHeader();

// Print fee record
void   printFeeRecord(const FeeRecord& f);

// Row converter
FeeRecord rowToFee(const Table& t, int row);

#endif
