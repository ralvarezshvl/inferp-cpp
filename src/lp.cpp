#include "inferp.hpp"
#include "Highs.h"
#include <cmath>

// From truth-table rows to the min and max of the target probability,
// following inferP.R. The Charnes-Cooper trick turns a conditional target
// P(X | Z) into a linear problem:
//
//   variables:  x_0 ... x_{n-1}  (one per truth-table row)  and  t
//   objective:  sum  target.xz[k] * x_k                  (minimised, then maximised)
//   row 0:      sum  x_k - t = 0
//   row 1:      sum  target.z[k] * x_k = 1
//   one row per constraint (see the loop in solveBounds)
//   bounds:     x_k >= 0,  t >= 0
//
// An unconditional target has z = all ones, so the same setup works.
// If there is no solution, the data contradict each other (NA in R).

// Solves the problem once, to find the minimum or the maximum.
// Returns false if there is no solution (the data contradict each other).
bool solveOnce(const HighsLp& lp, ObjSense sense, double& value) {
    Highs highs;
    highs.setOptionValue("output_flag", false);  // no solver messages on screen

    HighsLp problem = lp;
    problem.sense_ = sense;
    if (highs.passModel(problem) != HighsStatus::kOk) {
        return false;
    }
    highs.run();

    if (highs.getModelStatus() != HighsModelStatus::kOptimal) {
        return false;
    }
    value = highs.getInfo().objective_function_value;
    return true;
}

// Adds one row (equation or inequality) to the problem.
// coeffs has one number per variable; zeros are not stored.
void addRow(HighsLp& lp, const vector<double>& coeffs, double lower, double upper) {
    for (int k = 0; k < (int)coeffs.size(); k++) {
        if (coeffs[k] != 0) {
            lp.a_matrix_.index_.push_back(k);
            lp.a_matrix_.value_.push_back(coeffs[k]);
        }
    }
    lp.a_matrix_.start_.push_back((int)lp.a_matrix_.index_.size());
    lp.row_lower_.push_back(lower);
    lp.row_upper_.push_back(upper);
    lp.num_row_++;
}

Bounds solveBounds(const ProbRows& target, const vector<Constraint>& constraints) {
    int n = (int)target.xz.size();  // number of truth-table rows
    int t = n;                      // index of the extra variable t
    double inf = kHighsInf;

    HighsLp lp;
    lp.num_col_ = n + 1;
    lp.num_row_ = 0;
    lp.a_matrix_.format_ = MatrixFormat::kRowwise;
    lp.a_matrix_.start_ = {0};

    // Objective: the rows where target event and condition are both true
    for (int k = 0; k < n; k++) {
        lp.col_cost_.push_back(target.xz[k]);
    }
    lp.col_cost_.push_back(0);  // t does not appear in the objective

    // All variables are >= 0
    lp.col_lower_.assign(n + 1, 0);
    lp.col_upper_.assign(n + 1, inf);

    // Row 0: sum of all x_k - t = 0
    vector<double> row(n + 1, 0);
    for (int k = 0; k < n; k++) {
        row[k] = 1;
    }
    row[t] = -1;
    addRow(lp, row, 0, 0);

    // Row 1: the condition of the target has (scaled) probability 1
    row.assign(n + 1, 0);
    for (int k = 0; k < n; k++) {
        row[k] = target.z[k];
    }
    addRow(lp, row, 1, 1);

    // One row per constraint:
    //   P(X | Z) rel value            ->  sum (xz - value * z) x     rel  0
    //   P(X | Z) rel value * P(Y | Z) ->  sum (xz - value * q.xz) x  rel  0
    for (const Constraint& c : constraints) {
        row.assign(n + 1, 0);
        for (int k = 0; k < n; k++) {
            if (c.ratio) {
                row[k] = c.p.xz[k] - c.value * c.q.xz[k];
            } else {
                row[k] = c.p.xz[k] - c.value * c.p.z[k];
            }
        }
        if (c.rel == '=') {
            addRow(lp, row, 0, 0);
        } else if (c.rel == '<') {
            addRow(lp, row, -inf, 0);
        } else {  // '>'
            addRow(lp, row, 0, inf);
        }
    }

    Bounds result;
    result.min = NAN;
    result.max = NAN;
    result.feasible = solveOnce(lp, ObjSense::kMinimize, result.min) &&
                      solveOnce(lp, ObjSense::kMaximize, result.max);
    if (!result.feasible) {
        result.min = NAN;
        result.max = NAN;
    }
    return result;
}
