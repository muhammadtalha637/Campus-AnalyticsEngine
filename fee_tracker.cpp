#include "fee_tracker.h"
#include <iostream>
#include <iomanip>
#include <cstring>

// (month-length array is embedded inline in daysBetween)

static double myAtof(const char* s) {
    double val=0.0; bool dot=false; double frac=1.0;
    int start=0;
    if(s[0]=='-') start=1;
    for (int i=start; s[i]; i++) {
        if(s[i]=='.'){ dot=true; }
        else if(s[i]>='0'&&s[i]<='9'){
            if(!dot) val=val*10+(s[i]-'0');
            else { frac/=10.0; val+=(s[i]-'0')*frac; }
        }
    }
    return (s[0]=='-') ? -val : val;
}

static void doubleToStr(char* out, double v, int decimals=2) {
    // Handle negative
    if (v < 0) { out[0]='-'; doubleToStr(out+1,-v,decimals); return; }
    long long ip = (long long)v;
    double fp = v - (double)ip;
    // integer part
    char ibuf[32]; int ilen=0;
    if(ip==0){ ibuf[ilen++]='0'; }
    else { long long t=ip; char rev[32]; int ri=0;
           while(t>0){rev[ri++]=(char)('0'+t%10);t/=10;}
           for(int k=ri-1;k>=0;k--) ibuf[ilen++]=rev[k]; }
    ibuf[ilen]='\0';
    // fractional part
    long long mult=1; for(int i=0;i<decimals;i++) mult*=10;
    long long fd = (long long)(fp * mult + 0.5);
    char fbuf[16]; int flen=decimals;
    for(int i=decimals-1;i>=0;i--){ fbuf[i]=(char)('0'+fd%10); fd/=10; }
    fbuf[decimals]='\0';
    // combine
    int oi=0;
    for(int i=0;i<ilen;i++) out[oi++]=ibuf[i];
    out[oi++]='.';
    for(int i=0;i<flen;i++) out[oi++]=fbuf[i];
    out[oi]='\0';
}

FeeRecord rowToFee(const Table& t, int row) {
    FeeRecord f;
    safeCopy(f.roll,        t.data[row][0]);
    safeCopy(f.semester,    t.data[row][1]);
    safeCopy(f.amountDue,   t.data[row][2]);
    safeCopy(f.amountPaid,  t.data[row][3]);
    safeCopy(f.dueDate,     t.data[row][4]);
    safeCopy(f.paidDate,    t.data[row][5]);
    return f;
}

// ── validateDate ─────────────────────────────────────────────────────────────
bool validateDate(const char* date) {
    if ((int)strlen(date) != 10) return false;
    if (date[2]!='-' || date[5]!='-') return false;
    for (int i=0;i<10;i++) {
        if (i==2||i==5) continue;
        if (date[i]<'0'||date[i]>'9') return false;
    }
    int dd=(date[0]-'0')*10+(date[1]-'0');
    int mm=(date[3]-'0')*10+(date[4]-'0');
    if (mm<1||mm>12) return false;
    if (dd<1||dd>31) return false;
    return true;
}

// ── daysBetween ──────────────────────────────────────────────────────────────
// Returns d2 - d1 in days (positive if d2 > d1)
int daysBetween(const char* d1, const char* d2) {
    auto toDays = [](const char* d) -> int {
        int dd=(d[0]-'0')*10+(d[1]-'0');
        int mm=(d[3]-'0')*10+(d[4]-'0');
        int yy=(d[6]-'0')*1000+(d[7]-'0')*100+(d[8]-'0')*10+(d[9]-'0');
        // Days from year 0 (rough Gregorian)
        int total = yy * 365 + yy/4 - yy/100 + yy/400;
        int md[13]={0,31,28,31,30,31,30,31,31,30,31,30,31};
        // leap year adjustment
        bool leap = (yy%4==0 && (yy%100!=0 || yy%400==0));
        if(leap) md[2]=29;
        for (int m=1;m<mm;m++) total+=md[m];
        total+=dd;
        return total;
    };
    return toDays(d2) - toDays(d1);
}

// ── addFeeRecord ─────────────────────────────────────────────────────────────
bool addFeeRecord(const FeeRecord& f) {
    if (!validateDate(f.dueDate)) {
        std::cout << "[ERROR] Invalid due date format (use DD-MM-YYYY).\n";
        return false;
    }
    Table t = readTXT(FEE_FILE);
    // check duplicate
    for (int r=0; r<t.rows; r++) {
        if (strEqCI(t.data[r][0],f.roll) && strEqCI(t.data[r][1],f.semester)) {
            std::cout << "[ERROR] Fee record already exists for " << f.roll << " " << f.semester << ".\n";
            return false;
        }
    }
    const char* fields[FEE_COLS] = { f.roll, f.semester, f.amountDue, f.amountPaid, f.dueDate, f.paidDate };
    char row[MAX_LINE]; row[0]='\0';
    buildRow(row, fields, FEE_COLS);
    appendTXT(FEE_FILE, row);
    std::cout << "[OK] Fee record added.\n";
    return true;
}

// ── recordPayment ─────────────────────────────────────────────────────────────
bool recordPayment(const char* roll, const char* semester, double amount, const char* paidDate) {
    if (!validateDate(paidDate)) {
        std::cout << "[ERROR] Invalid paid date format (use DD-MM-YYYY).\n";
        return false;
    }
    Table t = readTXT(FEE_FILE);
    bool found = false;
    for (int r=0; r<t.rows; r++) {
        if (strEqCI(t.data[r][0],roll) && strEqCI(t.data[r][1],semester)) {
            double paid = myAtof(t.data[r][3]);
            paid += amount;
            char newPaid[32]; doubleToStr(newPaid, paid);
            safeCopy(t.data[r][3], newPaid);
            safeCopy(t.data[r][5], paidDate);
            found = true;
        }
    }
    if (!found) { std::cout << "[ERROR] Fee record not found.\n"; return false; }
    writeTXT(FEE_FILE, FEE_HEADER, t);
    std::cout << "[OK] Payment recorded.\n";
    return true;
}

// ── computeLateFine ──────────────────────────────────────────────────────────
double computeLateFine(const char* roll, const char* semester) {
    Table t = readTXT(FEE_FILE);
    for (int r=0; r<t.rows; r++) {
        if (strEqCI(t.data[r][0],roll) && strEqCI(t.data[r][1],semester)) {
            const char* paidDate = t.data[r][5];
            const char* dueDate  = t.data[r][4];
            if (strEqCI(paidDate,"UNPAID") || paidDate[0]=='\0') return 0.0;
            int days = daysBetween(dueDate, paidDate);
            if (days <= 0) return 0.0;
            int weeks = days / 7;
            double due  = myAtof(t.data[r][2]);
            double fine = due * 0.02 * weeks;
            return fine;
        }
    }
    return 0.0;
}

// ── generateReceipt ──────────────────────────────────────────────────────────
void generateReceipt(const char* roll, const char* semester) {
    Table t = readTXT(FEE_FILE);
    int ri = -1;
    for (int r=0; r<t.rows; r++) {
        if (strEqCI(t.data[r][0],roll) && strEqCI(t.data[r][1],semester)) { ri=r; break; }
    }
    if (ri==-1) { std::cout << "[ERROR] Fee record not found.\n"; return; }

    double due   = myAtof(t.data[ri][2]);
    double paid  = myAtof(t.data[ri][3]);
    double fine  = computeLateFine(roll, semester);
    double total = due + fine;
    double bal   = total - paid;

    Student stu = searchByRoll(roll);
    std::cout << "\n";
    std::cout << std::string(50,'=') << "\n";
    std::cout << "           FEE RECEIPT\n";
    std::cout << std::string(50,'=') << "\n";
    std::cout << std::left << std::setw(20) << "Student:"  << stu.name << " (" << roll << ")\n";
    std::cout << std::left << std::setw(20) << "Semester:" << semester << "\n";
    std::cout << std::left << std::setw(20) << "Due Date:" << t.data[ri][4] << "\n";
    std::cout << std::left << std::setw(20) << "Paid Date:" << t.data[ri][5] << "\n";
    std::cout << std::string(50,'-') << "\n";
    std::cout << std::left << std::setw(30) << "Tuition Fee:"
              << std::right << std::setw(10) << std::fixed << std::setprecision(2) << due << "\n";
    if (fine > 0.0)
        std::cout << std::left << std::setw(30) << "Late Fine:"
                  << std::right << std::setw(10) << fine << "\n";
    std::cout << std::left << std::setw(30) << "Total Due:"
              << std::right << std::setw(10) << total << "\n";
    std::cout << std::left << std::setw(30) << "Amount Paid:"
              << std::right << std::setw(10) << paid << "\n";
    std::cout << std::string(50,'-') << "\n";
    std::cout << std::left << std::setw(30) << "Balance:"
              << std::right << std::setw(10) << bal << "\n";
    std::cout << std::string(50,'=') << "\n";
}

// ── getDefaulters (bubble sort by outstanding amount desc) ────────────────────
int getDefaulters(FeeRecord out[], int maxOut) {
    Table t = readTXT(FEE_FILE);
    double bals[MAX_ROWS]; int n=0;
    // gather records with balance > 0
    for (int r=0; r<t.rows && n<maxOut; r++) {
        double due  = myAtof(t.data[r][2]);
        double paid = myAtof(t.data[r][3]);
        const char* pd = t.data[r][5];
        if (strEqCI(pd,"UNPAID")||pd[0]=='\0') {
            // not paid yet, check if past due - we include all unpaid
            double bal = due - paid;
            if (bal > 0.0) {
                out[n] = rowToFee(t, r);
                bals[n] = bal;
                n++;
            }
        } else {
            double fine = computeLateFine(t.data[r][0], t.data[r][1]);
            double bal  = (due + fine) - paid;
            if (bal > 0.0) {
                out[n] = rowToFee(t, r);
                bals[n] = bal;
                n++;
            }
        }
    }
    // Bubble sort descending by balance
    for (int i=0;i<n-1;i++)
        for (int j=0;j<n-i-1;j++)
            if (bals[j] < bals[j+1]) {
                double tb=bals[j]; bals[j]=bals[j+1]; bals[j+1]=tb;
                FeeRecord tf=out[j]; out[j]=out[j+1]; out[j+1]=tf;
            }
    return n;
}

void printFeeHeader() {
    std::cout << std::left
              << std::setw(14) << "Roll"
              << std::setw(12) << "Semester"
              << std::setw(12) << "Due"
              << std::setw(12) << "Paid"
              << std::setw(12) << "Due Date"
              << std::setw(12) << "Paid Date"
              << "\n" << std::string(74,'-') << "\n";
}

void printFeeRecord(const FeeRecord& f) {
    std::cout << std::left
              << std::setw(14) << f.roll
              << std::setw(12) << f.semester
              << std::setw(12) << f.amountDue
              << std::setw(12) << f.amountPaid
              << std::setw(12) << f.dueDate
              << std::setw(12) << f.paidDate
              << "\n";
}
