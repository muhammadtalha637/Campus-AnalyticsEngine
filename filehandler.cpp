#include "filehandler.h"
#include <iostream>
#include <fstream>
#include <cstring>

// ── trim leading/trailing whitespace ────────────────────────────────────────
void trimStr(char* s) {
    int len = (int)strlen(s);
    int start = 0;
    while (start < len && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n'))
        start++;
    int end = len - 1;
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n'))
        end--;
    int i = 0;
    for (int j = start; j <= end; j++) s[i++] = s[j];
    s[i] = '\0';
}

void safeCopy(char* dst, const char* src, int maxLen) {
    int i = 0;
    while (src[i] && i < maxLen - 1) { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

bool strEqCI(const char* a, const char* b) {
    int i = 0;
    while (a[i] && b[i]) {
        char ca = (a[i] >= 'A' && a[i] <= 'Z') ? (a[i] + 32) : a[i];
        char cb = (b[i] >= 'A' && b[i] <= 'Z') ? (b[i] + 32) : b[i];
        if (ca != cb) return false;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

bool strContainsCI(const char* haystack, const char* needle) {
    int hlen = (int)strlen(haystack);
    int nlen = (int)strlen(needle);
    if (nlen == 0) return true;
    for (int i = 0; i <= hlen - nlen; i++) {
        bool match = true;
        for (int j = 0; j < nlen && match; j++) {
            char ch = (haystack[i+j] >= 'A' && haystack[i+j] <= 'Z') ? (haystack[i+j]+32) : haystack[i+j];
            char cn = (needle[j]      >= 'A' && needle[j]      <= 'Z') ? (needle[j]+32)      : needle[j];
            if (ch != cn) match = false;
        }
        if (match) return true;
    }
    return false;
}

// ── Parse one CSV line into fields[] (handles quoted fields) ────────────────
static int parseLine(const char* line, char fields[][MAX_FIELD], int maxCols) {
    int col = 0, fi = 0;
    bool inQuote = false;
    for (int i = 0; line[i] && col < maxCols; i++) {
        char c = line[i];
        if (c == '"') {
            inQuote = !inQuote;
        } else if (c == ',' && !inQuote) {
            fields[col][fi] = '\0';
            trimStr(fields[col]);
            col++; fi = 0;
        } else if (c == '\r' || c == '\n') {
            break;
        } else {
            if (fi < MAX_FIELD - 1) fields[col][fi++] = c;
        }
    }
    fields[col][fi] = '\0';
    trimStr(fields[col]);
    col++;
    return col;
}

// ── readTXT: character-loop based file reader ────────────────────────────────
Table readTXT(const char* filename) {
    Table t;
    t.rows = 0;
    t.cols = 0;

    std::ifstream f(filename);
    if (!f.is_open()) return t;

    char line[MAX_LINE];
    bool firstLine = true;
    int  li = 0;
    char c;

    while (f.get(c)) {
        if (c == '\n' || c == '\r') {
            if (li == 0) continue;   // skip blank lines
            line[li] = '\0';
            li = 0;
            if (firstLine) { firstLine = false; continue; } // skip header

            char fields[MAX_COLS][MAX_FIELD];
            // zero-initialise
            for (int i = 0; i < MAX_COLS; i++) fields[i][0] = '\0';

            int cols = parseLine(line, fields, MAX_COLS);
            if (cols > t.cols) t.cols = cols;

            if (t.rows < MAX_ROWS) {
                for (int i = 0; i < cols; i++)
                    safeCopy(t.data[t.rows][i], fields[i]);
                t.rows++;
            }
        } else {
            if (li < MAX_LINE - 1) line[li++] = c;
        }
    }
    // handle file with no trailing newline
    if (li > 0) {
        line[li] = '\0';
        if (!firstLine) {
            char fields[MAX_COLS][MAX_FIELD];
            for (int i = 0; i < MAX_COLS; i++) fields[i][0] = '\0';
            int cols = parseLine(line, fields, MAX_COLS);
            if (cols > t.cols) t.cols = cols;
            if (t.rows < MAX_ROWS) {
                for (int i = 0; i < cols; i++)
                    safeCopy(t.data[t.rows][i], fields[i]);
                t.rows++;
            }
        }
    }
    f.close();
    return t;
}

// ── writeTXT ─────────────────────────────────────────────────────────────────
void writeTXT(const char* filename, const char* header, Table& t) {
    std::ofstream f(filename);
    if (!f.is_open()) { std::cerr << "Cannot write: " << filename << "\n"; return; }
    f << header << "\n";
    for (int r = 0; r < t.rows; r++) {
        for (int c = 0; c < t.cols; c++) {
            // wrap in quotes if field contains a comma
            bool needsQuote = false;
            for (int k = 0; t.data[r][c][k]; k++)
                if (t.data[r][c][k] == ',') { needsQuote = true; break; }
            if (needsQuote) f << '"' << t.data[r][c] << '"';
            else            f << t.data[r][c];
            if (c < t.cols - 1) f << ',';
        }
        f << "\n";
    }
    f.close();
}

// ── appendTXT ────────────────────────────────────────────────────────────────
void appendTXT(const char* filename, const char* row) {
    std::ofstream f(filename, std::ios::app);
    if (!f.is_open()) { std::cerr << "Cannot append: " << filename << "\n"; return; }
    f << row << "\n";
    f.close();
}

// ── findRow ──────────────────────────────────────────────────────────────────
int findRow(const Table& t, int colIndex, const char* value) {
    for (int r = 0; r < t.rows; r++) {
        if (strEqCI(t.data[r][colIndex], value)) return r;
    }
    return -1;
}

// ── rowExists ────────────────────────────────────────────────────────────────
bool rowExists(const Table& t, int colIndex, const char* value) {
    return findRow(t, colIndex, value) != -1;
}

// ── buildRow ─────────────────────────────────────────────────────────────────
void buildRow(char* out, const char* fields[], int n) {
    out[0] = '\0';
    for (int i = 0; i < n; i++) {
        bool needsQuote = false;
        for (int k = 0; fields[i][k]; k++)
            if (fields[i][k] == ',') { needsQuote = true; break; }
        if (needsQuote) {
            strcat(out, "\"");
            strcat(out, fields[i]);
            strcat(out, "\"");
        } else {
            strcat(out, fields[i]);
        }
        if (i < n - 1) strcat(out, ",");
    }
}
