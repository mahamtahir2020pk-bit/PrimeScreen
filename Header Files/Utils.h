// Utils.h - small helper functions 
#ifndef UTILS_H
#define UTILS_H

#include <iostream>
#include <string>
#include <cstdlib>
using namespace std;

// Thrown when the input stream is closed (Ctrl+D / Ctrl+Z) so the program can save and exit.
struct InputClosed {};

// Removes spaces, tabs, newlines from both ends of a string.
inline string trim(const string& s) {
    size_t b = 0, e = s.size();

    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n'))
        b++;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n'))
        e--;

    return s.substr(b, e - b);
}

// Converts text to a whole number and eturns false if the text contains anything else.
inline bool toInt(const string& text, int& out) {
    string s = trim(text);
    if (s.empty() || s.size() > 9) 
        return false;   // 9 digits always fit in an int
    int v = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') 
            return false;
        v = v * 10 + (s[i] - '0');
    }
    out = v;
    return true;
}

//safe keyboard input

inline string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) throw InputClosed();
    return line;
}

// Keeps asking until the user types a correct number.
inline int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s.empty())
        {
            cout << "  [!] Input cannot be empty.\n"; 
            continue; 
        }
        int v = 0;
        if (!toInt(s, v))
        {
            cout << "  [!] '" << s << "' is not a valid whole number.\n"; 
            continue;
        }
        if (v < lo || v > hi)
        { 
            cout << "  [!] Please enter a number from " << lo << " to " << hi << ".\n"; 
            continue;
        }
        return v;
    }
}

// Keeps asking until the user types a non-empty 

inline string readText(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s.empty())
        {
            cout << "  [!] Input cannot be empty.\n"; 
            continue;
        }
        if (s.size() > 25)
        {
            cout << "  [!] Too long (maximum 25 characters).\n";
            continue;
        }
        if (s.find('|') != string::npos)
        {
            cout << "  [!] Please do not use the '|' character.\n"; 
            continue;
        }
        return s;
    }
}

inline bool readYesNo(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt + " (y/n): "));
        if (s == "y" || s == "Y")
            return true;
        if (s == "n" || s == "N")
            return false;
        cout << "  [!] Please type y or n.\n";
    }
}

inline void pause() { readLine("\n  Press Enter to continue..."); }

// text helpers

// Splits "a|b|c" into parts[]. Returns the number of parts, or -1 if there are more than maxParts.
inline int splitLine(const string& line, string parts[], int maxParts) {
    int count = 0;
    size_t start = 0;
    while (true) {
        size_t pos = line.find('|', start);
        if (count >= maxParts)
            return -1;
        if (pos == string::npos)
        {
            parts[count++] = line.substr(start);
            break;
        }
        parts[count++] = line.substr(start, pos - start);
        start = pos + 1;
    }
    return count;
}

inline string padRight(const string& s, int width) {
    string r = s;
    while ((int)r.size() < width) r += ' ';
    return r;
}

// Seat label such as "C5" (row 2, column 4 when counting from 0).
inline string seatLabel(int row, int col) {
    return string(1, (char)('A' + row)) + to_string(col + 1);
}

// "C5" for one seat, "C5-C8" for a block of seats.
inline string seatRange(int row, int col, int count) {
    if (count <= 1) 
        return seatLabel(row, col);
    return seatLabel(row, col) + "-" + seatLabel(row, col + count - 1);
}

// Reads a seat such as "C5" and checks it is inside a hall of rows x cols.
inline bool parseSeat(const string& text, int rows, int cols, int& row, int& col) {
    string s = trim(text);
    if (s.size() < 2)
        return false;
    char ch = s[0];
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    if (ch < 'A' || ch >= 'A' + rows) 
        return false;
    int n = 0;
    if (!toInt(s.substr(1), n))
        return false;
    if (n < 1 || n > cols)
        return false;
    row = ch - 'A';
    col = n - 1;
    return true;
}

inline string two(int v) 
{ 
    return v < 10 ? "0" + to_string(v) : to_string(v);
}

// Seconds since midnight -> "09:05"
inline string clockTime(int seconds) {
    return two((seconds / 3600) % 24) + ":" + two((seconds / 60) % 60);
}

// Number with one decimal place, e.g. 3.4
inline string fixed1(double v) {
    long x = (long)(v * 10.0 + 0.5);
    return to_string(x / 10) + "." + to_string(x % 10);
}

// Random customer name for the generated dataset and the simulation.
inline string randomName() {
    static const char* first[10] = { "Ali", "Ayesha", "Hamza", "Fatima", "Usman", "Sara", "Bilal", "Zainab", "Omar", "Hira" };
    static const char* last[10] = { "Khan", "Malik", "Raza", "Siddiqui", "Qureshi", "Butt", "Sheikh", "Chaudhry", "Ansari", "Farooqi" };
    return string(first[rand() % 10]) + " " + last[rand() % 10];
}

#endif
