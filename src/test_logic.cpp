#include "inferp.hpp"
#include <iostream>

bool evaluate(const string& text, const vector<string>& atoms, int row);  // written in logic.cpp

int passed = 0;  // number of checks that passed
int failed = 0;  // number of checks that failed

// Turns a list of 0s and 1s into a text, e.g. [0,1,0,1] -> "0101"
string toText(const vector<int>& list) {
    string text = "";
    for (int value : list) {
        text += (value == 1) ? "1" : "0";
    }
    return text;
}

// Prints OK or FAIL and counts the result
void check(const string& name, const string& result, const string& expected) {
    if (result == expected) {
        cout << "OK    " << name << " -> " << result << endl;
        passed++;
    } else {
        cout << "FAIL  " << name << " -> " << result << " (expected " << expected << ")" << endl;
        failed++;
    }
}

// Checks the column of a sentence in rows 0 to 3 (atoms a and b)
void checkColumn(const string& text, const string& expected) {
    vector<string> atoms = {"a", "b"};
    vector<int> column;
    for (int row = 0; row < 4; row++) {
        column.push_back(evaluate(text, atoms, row) ? 1 : 0);
    }
    check(text, toText(column), expected);
}

// Checks the atoms found in a list of sentences
void checkAtoms(const vector<string>& sentences, const string& expected) {
    vector<string> atoms = findAtoms(sentences);
    string result = "";
    for (const string& name : atoms) {
        if (result != "") {
            result += " ";
        }
        result += name;
    }
    check("findAtoms", result, expected);
}

// Checks the two lists of P(event | cond)
void checkProbRows(const vector<string>& atoms, const string& event, const string& cond,
                   const string& expectedXZ, const string& expectedZ) {
    ProbRows p = makeProbRows(event, cond, atoms);
    string name = "P(" + event + " | " + cond + ")";
    check(name + " xz", toText(p.xz), expectedXZ);
    check(name + " z", toText(p.z), expectedZ);
}

int main() {
    // The reader: each column must match the truth table
    checkColumn("a * b", "0001");
    checkColumn("a & b", "0001");
    checkColumn("a + b", "0111");
    checkColumn("-a", "1010");
    checkColumn("a > b", "1011");
    checkColumn("--a", "0101");
    checkColumn("  a*b  ", "0001");
    checkColumn("-(a + b)", "1000");
    checkColumn("-a * b", "0010");
    checkColumn("a + b * -a", "0111");
    checkColumn("a > b & a", "0001");

    // findAtoms
    checkAtoms({"b * a", "-a"}, "a b");
    checkAtoms({"car1 + car2", "I", "car1 > b"}, "I b car1 car2");

    // makeProbRows with atoms a and b (empty condition = always true)
    checkProbRows({"a", "b"}, "a * b", "", "0001", "1111");
    checkProbRows({"a", "b"}, "a", "", "0101", "1111");
    checkProbRows({"a", "b"}, "b", "a", "0001", "0101");

    // makeProbRows with the condition I as an atom, as in the R examples
    checkProbRows({"I", "a", "b"}, "a", "I", "00010001", "01010101");

    cout << endl << passed << " checks passed, " << failed << " failed" << endl;
    return 0;
}