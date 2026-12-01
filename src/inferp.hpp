#pragma once
#include <string>
#include <vector>
using namespace std;

// P(X | Z) as truth-table rows
struct ProbRows {
    vector<int> xz;  // rows where X and Z are true
    vector<int> z;   // rows where Z is true
};

// One known probability, e.g. P(a | I) = 0.2
struct Constraint {
    ProbRows p;
    char rel;      // '=', '<' (<=) or '>' (>=)
    double value;
};

// Result: min and max, or not feasible
struct Bounds {
    bool feasible;  // false if the data contradict each other
    double min;
    double max;
};

//sorted list of atoms in the expressions
vector<string> findAtoms(const vector<string>& expressions);

//P(event | cond) as truth-table rows
ProbRows makeProbRows(const string& event, const string& cond, const vector<string>& atoms);

//min and max of the target probability
Bounds solveBounds(const ProbRows& target, const vector<Constraint>& constraints);