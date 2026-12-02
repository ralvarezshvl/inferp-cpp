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
// or, if ratio is true, a comparison of two probabilities with the same
// condition, e.g. P(a | I) = 2 * P(b | I)
struct Constraint {
    ProbRows p;
    char rel;      // '=', '<' (<=) or '>' (>=)
    double value;  // the number, or the factor in front of P(Y | Z) if ratio is true
    bool ratio = false;  // true: P(X | Z) rel value * P(Y | Z)
    ProbRows q;          // P(Y | Z), only used when ratio is true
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