#ifndef FILEHANDLER_H
#define FILEHANDLER_H

#include <iostream>
#include <fstream>
#include <cstring>

// Maximum sizes
const int MAX_ROWS    = 500;
const int MAX_COLS    = 10;
const int MAX_FIELD   = 128;
const int MAX_LINE    = 1024;

// 2-D string table type
struct Table {
    char data[MAX_ROWS][MAX_COLS][MAX_FIELD];
    int  rows;
    int  cols;
};

// Read entire file (skips header row) into Table
Table readTXT(const char* filename);

// Overwrite file with header row + all rows in Table
void  writeTXT(const char* filename, const char* header, Table& t);

// Append one row (comma-separated fields) to existing file
void  appendTXT(const char* filename, const char* row);

// Linear search: returns row index where t.data[r][colIndex] == value, -1 if not found
int   findRow(const Table& t, int colIndex, const char* value);

// Returns true if any row has value at colIndex
bool  rowExists(const Table& t, int colIndex, const char* value);

// Helper: trim whitespace in-place
void  trimStr(char* s);

// Helper: copy src to dst safely
void  safeCopy(char* dst, const char* src, int maxLen = MAX_FIELD);

// Helper: compare two strings (case-insensitive)
bool  strEqCI(const char* a, const char* b);

// Helper: check if haystack contains needle (case-insensitive)
bool  strContainsCI(const char* haystack, const char* needle);

// Build a comma-separated row string from fields
void  buildRow(char* out, const char* fields[], int n);

#endif
