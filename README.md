# Campus Analytics Engine
**BS Artificial Intelligence — Programming Fundamentals Project**

A multi-file, menu-driven data analytics system for managing a fictional university campus.
Manages student records, course enrollments, attendance, grades, and fee transactions.

---

## Features

| Module | Functionality |
|--------|--------------|
| **filehandler** | Character-loop file I/O, CSV parsing, linear search |
| **student_ops** | Add / search / update / soft-delete students, selection sort |
| **course_ops** | Enroll (6-way validation), drop, credit load, prerequisite check |
| **attendance** | Mark P/A/L, attendance %, shortage list, undo session, daily sheet |
| **grades** | Enter marks, best-3-of-5 quizzes, weighted total, letter grade, GPA, class stats |
| **fee_tracker** | Record payments, manual date arithmetic, late fines (2%/week), receipt |
| **reports** | Merit list, attendance/fee defaulters, semester results, dept summary, file export |
| **main** | 3-level nested menu + **Search-As-You-Type** live filter (bonus) |

---

## Project Structure

```
campus_analytics/
├── filehandler.h / filehandler.cpp   ← File I/O (standalone)
├── student_ops.h / student_ops.cpp   ← Student management
├── course_ops.h  / course_ops.cpp    ← Course & enrollment
├── attendance.h  / attendance.cpp    ← Attendance tracking
├── grades.h      / grades.cpp        ← Grade computation
├── fee_tracker.h / fee_tracker.cpp   ← Fee management
├── reports.h     / reports.cpp       ← Reports & export
├── main.cpp                          ← Entry point & menus
│
├── students.txt        ← roll, name, dept, cgpa, status
├── courses.txt         ← code, title, credits, seats, prereq
├── enrollments.txt     ← roll, course_code, semester, status
├── attendance_log.txt  ← roll, course_code, date, status (P/A/L)
├── fees.txt            ← roll, semester, amount_due, amount_paid, due_date, paid_date
└── grades.txt          ← roll, course_code, semester, weighted_total, gpa_points, letter_grade
```

---

## Compile & Run

### Linux / macOS
```bash
g++ -std=c++11 -o campus_analytics \
    main.cpp filehandler.cpp student_ops.cpp course_ops.cpp \
    attendance.cpp grades.cpp fee_tracker.cpp reports.cpp

./campus_analytics
```

### Windows (MinGW / g++)
```cmd
g++ -std=c++11 -o campus_analytics.exe ^
    main.cpp filehandler.cpp student_ops.cpp course_ops.cpp ^
    attendance.cpp grades.cpp fee_tracker.cpp reports.cpp

campus_analytics.exe
```

> **Note:** All `.txt` data files must be in the **same directory** as the executable.

---

## Sample Run

```
  ╔══════════════════════════════════════════════════════╗
  ║         CAMPUS ANALYTICS ENGINE  v1.0               ║
  ║         BS Artificial Intelligence                  ║
  ╚══════════════════════════════════════════════════════╝

  ┌─── MAIN MENU ──────────────────────────────────┐
  │  1.  Student Management                        │
  │  2.  Course & Enrollment                       │
  │  3.  Attendance                                │
  │  4.  Grades                                    │
  │  5.  Fee Tracker                               │
  │  6.  Reports                                   │
  │  0.  Exit                                      │
  └────────────────────────────────────────────────┘
  Choice: 6 → 1 (Merit List)

  ======================================================================
                          MERIT LIST
  ======================================================================
  Rank  Roll          Name                     Dept      CGPA
  ---------------------------------------------------------------
  1     BSAI-24-001   Ali Hassan               AI        3.85
  2     BSAI-23-001   Zara Sheikh              AI        3.75
  ...
```

---

## Key Design Decisions

### File I/O (no getline splitting)
`readTXT()` reads the file character-by-character using `std::ifstream::get(c)`, building
lines manually and then parsing CSV fields with a quote-aware loop — no `std::getline`
splitting, no `#include <algorithm>`.

### Sorting
- **Merit list / active students** → selection sort (ascending/descending by CGPA or roll)
- **Fee defaulters** → bubble sort descending by outstanding balance
- **Class statistics median** → bubble sort on a local double array

### Date Arithmetic (`daysBetween`)
Converts DD-MM-YYYY strings to a total day count using a manual Gregorian formula
(leap-year aware). No `#include <ctime>`.

### Roll Validation
`validateRoll()` checks the exact pattern `BSAI-YY-XXX` using `strlen` and character
comparisons — no regex, no STL.

### Search-As-You-Type (Bonus)
Available at **Student Management → Option 4**. User types one character at a time in a
`while` loop; after each keystroke the matching student list is reprinted using
`strContainsCI()` (substring matching via length + index comparisons). Backspace
(ASCII 127/8) shrinks the prefix; ENTER exits.

---

## Constraints Satisfied

| Constraint | Status |
|-----------|--------|
| No `#include <algorithm>` | ✅ |
| No `#include <map>` / `<set>` | ✅ |
| No `class` keyword (struct only) | ✅ |
| No `#include <ctime>` | ✅ |
| No hardcoded data (all from .txt) | ✅ |
| Multi-file structure (8 .cpp/.h) | ✅ |
| Cross-file function calls | ✅ |
| 5 data .txt files | ✅ |
| Bonus: search-as-you-type | ✅ |

---

## Suggested Commit History

```
1. init: project structure and filehandler module
2. feat: student_ops – add, search, update, soft delete
3. feat: course_ops – enroll, drop, credit load, prerequisite check
4. feat: attendance – mark, percentage, shortage, undo, daily sheet
5. feat: grades – marks entry, weighted total, letter grade, GPA
6. feat: fee_tracker – payments, late fine, date arithmetic, receipt
7. feat: reports – merit list, defaulters, dept summary, file export
8. feat: main – 3-level menu, search-as-you-type bonus
9. chore: sample data files and README
```
