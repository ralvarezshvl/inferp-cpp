## Runs every example with the original R inferP() and saves the results
## to reference/expected.csv, so the C++ version can be checked against them.
##
## Run from the project folder:
##   Rscript reference/generate_expected.R
## (on Windows, with the full path to Rscript.exe if it is not on the PATH)

## Find the folder of this script, so it works from any working directory
args <- commandArgs(trailingOnly = FALSE)
file_arg <- grep('^--file=', args, value = TRUE)
here <- if (length(file_arg) > 0) {
    dirname(normalizePath(sub('^--file=', '', file_arg[1])))
} else {
    getwd()
}

source(file.path(here, 'inferP.R'))

## Collects one row per example
results <- data.frame(name = character(), source = character(),
                      min = character(), max = character())

## Runs one example and stores its min and max.
## `call` is evaluated here (lazily), so inferP() still sees the literal
## expressions it needs for substitute().
run <- function(name, source, call) {
    value <- tryCatch(
        suppressWarnings(call),
        error = function(e) {
            message('ERROR in ', name, ': ', conditionMessage(e))
            c(min = NA, max = NA)
        }
    )
    fmt <- function(x) if (is.na(x)) 'NA' else format(x, digits = 15)
    results[nrow(results) + 1, ] <<- c(name, source, fmt(value[['min']]), fmt(value[['max']]))
    cat(sprintf('%-32s %-28s min = %-18s max = %s\n',
                name, source, fmt(value[['min']]), fmt(value[['max']])))
}

## ---------------------------------------------------------------
## Examples from inferP_examples.R
## ---------------------------------------------------------------

run('ex_arithmetic', 'inferP_examples.R:3', inferP(
    target = P(-h | f & J),
    P(-h + -s | f & J) == 1,
    P(-h & -s | f & J) == 0.1,
    P(h | f  & J) == P(s | f & J)
))

run('ex_bang_parentheses', 'inferP_examples.R:12', inferP(
    target = P(!h | f & J),
    P((!h) + (!s) | f & J) == 1,
    P((!h) & (!s) | f & J) == 0.1,
    P(h | f  & J) == P(s | f & J)
))

run('ex_tilde', 'inferP_examples.R:20', inferP(
    target = P(!h ~ f & J),
    P(!h || !s ~ f & J) == 1,
    P(!h & !s ~ f & J) == 0.1,
    P(h ~ f  & J) == P(s ~ f & J),
    solidus = FALSE
))

run('trivial_no_constraints', 'inferP_examples.R:31', inferP(p(x)))

run('trivial_geq', 'inferP_examples.R:35', inferP(p(x), p(x) >= 0.3))

run('trivial_negation', 'inferP_examples.R:39', inferP(
    p(x),
    p(!x) == 0.5
))

run('conditional_negation_geq', 'inferP_examples.R:46', inferP(
    p(x | I),
    p(!x | I) >= 0.3
))

run('conditional_negation_eq', 'inferP_examples.R:53', inferP(
    p(x | I),
    p(!x | I) == 0.5
))

run('inclusion_exclusion', 'inferP_examples.R:60', inferP(
    p(x + y | I),
    p(x | I) == 0.3,
    p(y | I) == 0.5,
    p(x & y | I) == 0.1
))

run('no_restriction', 'inferP_examples.R:69', inferP(
    p(x | a & b),
    p(x | a) == 0.5,
    p(x | b) == 0.3
))

run('product_rule', 'inferP_examples.R:77', inferP(
    p(a & b | z),
    p(a | b & z) == 1/2,
    p(b | z) == 0.3
))

run('product_rule_inverse', 'inferP_examples.R:85', inferP(
    p(a | b & z),
    p(a & b | z) == 0.15,
    p(b | z) == 0.3
))

run('inconsistent', 'inferP_examples.R:93', inferP(
    P(x | !x & I),
    P(x | I) == 1
))

run('certain_stays_certain', 'inferP_examples.R:100', inferP(
    P(x | y & I),
    P(x | I) == 1
))

run('monty_short', 'inferP_examples.R:108', inferP(
    p(c1 | y1 & h2),
    p(c1 + c2 + c3) == 1,
    p(c1 & c2) == 0,
    p(c1 & c3) == 0,
    p(c2 & c3) == 0,
    p(h1 & y1) == 0,
    p(h2 & y2) == 0,
    p(h3 & y3) == 0,
    p(h1 & c1) == 0,
    p(h2 & c2) == 0,
    p(h3 & c3) == 0,
    p(h1 & h2) == 0,
    p(h1 & h3) == 0,
    p(h2 & h3) == 0,
    p(h1 + h2 + h3) == 1,
    p(h2 | c1 & y1) == 0.5,
    p(h3 | c1 & y1) == 0.5,
    p(c1) == 1/3,
    p(c2) == 1/3,
    p(c3) == 1/3,
    p(c1 | y1) == 1/3,
    p(c2 | y1) == 1/3,
    p(c3 | y1) == 1/3
))

run('monty_short_no_exhaustive', 'inferP_examples.R:136', inferP(
    p(c1 | y1 & h2),
    p(c1 & c2) == 0,
    p(c1 & c3) == 0,
    p(c2 & c3) == 0,
    p(h1 & y1) == 0,
    p(h2 & y2) == 0,
    p(h3 & y3) == 0,
    p(h1 & c1) == 0,
    p(h2 & c2) == 0,
    p(h3 & c3) == 0,
    p(h1 & h2) == 0,
    p(h1 & h3) == 0,
    p(h2 & h3) == 0,
    p(h1 + h2 + h3) == 1,
    p(h2 | c1 & y1) == 0.5,
    p(h3 | c1 & y1) == 0.5,
    p(c1) == 1/3,
    p(c2) == 1/3,
    p(c3) == 1/3,
    p(c1 | y1) == 1/3,
    p(c2 | y1) == 1/3,
    p(c3 | y1) == 1/3
))

run('monty_ratio', 'inferP_examples.R:164', inferP(
    P(car1 | you1 & host2 & I),
    P(car1 + car2 + car3 | I) == 1,
    P(car1 & car2 | I) == 0,
    P(car1 & car3 | I) == 0,
    P(car2 & car3 | I) == 0,
    P(host1 & you1 | I) == 0,
    P(host2 & you2 | I) == 0,
    P(host3 & you3 | I) == 0,
    P(host1 & car1 | I) == 0,
    P(host2 & car2 | I) == 0,
    P(host3 & car3 | I) == 0,
    P(host1 & host2 | I) == 0,
    P(host1 & host3 | I) == 0,
    P(host2 & host3 | I) == 0,
    P(host1 + host2 + host3 | I) == 1,
    P(host2 | car1 & you1 & I) == P(host3 | car1 & you1 & I),
    P(car1 | I) == 1/3,
    P(car2 | I) == 1/3,
    P(car3 | I) == 1/3,
    P(car1 | you1 & I) == 1/3,
    P(car2 | you1 & I) == 1/3,
    P(car3 | you1 & I) == 1/3
))

run('monty_inequalities', 'inferP_examples.R:191', inferP(
    p(c1 | y1 & h2 & I),
    p(c1 + c2 + c3 | I) == 1,
    p(c1 & c2 | I) == 0,
    p(c1 & c3 | I) == 0,
    p(c2 & c3 | I) == 0,
    p(h1 & y1 | I) == 0,
    p(h2 & y2 | I) == 0,
    p(h3 & y3 | I) == 0,
    p(h1 & c1 | I) == 0,
    p(h2 & c2 | I) == 0,
    p(h3 & c3 | I) == 0,
    p(h1 & h2 | I) == 0,
    p(h1 & h3 | I) == 0,
    p(h2 & h3 | I) == 0,
    p(h1 + h2 + h3 | I) == 1,
    p(h2 | c1 & y1 & I) == p(h3 | c1 & y1 & I),
    p(c1 | I) >= 1/3 + 1/6,
    p(c2 | I) == 1/3,
    p(c3 | I) <= 1/3 - 1/6,
    p(c1 | y1 & I) >= 1/3 + 1/6,
    p(c2 | y1 & I) == 1/3,
    p(c3 | y1 & I) <= 1/3 - 1/6
))

run('gregory', 'inferP_examples.R:226', inferP(
    target = P(R3 | ((R2 & G1) + (G2 & R1) + (R2 & R1)) & I),
    P(R1 | I) == 1/2,
    P(G1 | I) == 1/2,
    P(R2 | R1 & I) == 2/5,
    P(G2 | R1 & I) == 3/5,
    P(R2 | G1 & I) == 3/5,
    P(R3 | R2 & R1 & I) == 1/4,
    P(R3 | R2 & G1 & I) == 2/4,
    P(R3 | G2 & R1 & I) == 2/4
))

## Same as above, with the commented-out line 240 switched on
run('gregory_exclusive', 'inferP_examples.R:240', inferP(
    target = P(R3 | ((R2 & G1) + (G2 & R1) + (R2 & R1)) & I),
    P(R1 | I) == 1/2,
    P(G1 | I) == 1/2,
    P(R2 | R1 & I) == 2/5,
    P(G2 | R1 & I) == 3/5,
    P(R2 | G1 & I) == 3/5,
    P(R3 | R2 & R1 & I) == 1/4,
    P(R3 | R2 & G1 & I) == 2/4,
    P(R3 | G2 & R1 & I) == 2/4,
    P(R1 & G1 | I) == 0,
    P(R2 & G2 | I) == 0
))

## ---------------------------------------------------------------
## Examples from the documentation in inferP.R
## ---------------------------------------------------------------

run('doc_no_constraints', 'inferP.R:98', inferP(
    target = P(a | h)
))

run('doc_inequality', 'inferP.R:103', inferP(
    target = P(a | h),
    P(-a | h) >= 0.2
))

run('doc_and_bounds', 'inferP.R:110', inferP(
    target = P(a & b | h),
    P(a | h) == 0.3,
    P(b | h) == 0.6
))

run('doc_and_determined', 'inferP.R:118', inferP(
    target = P(a & b | h),
    P(a | h) == 0.3,
    P(b | a & h) == 0.2
))

run('doc_modus_ponens', 'inferP.R:125', inferP(
    target = P(b | I),
    P(a | I) == 1,
    P(a > b | I) == 1
))

run('doc_cut_rule', 'inferP.R:132', inferP(
    target = P(X + Y | I & J),
    P(A & X | I) == 1,
    P(Y | A & J) == 1
))

run('doc_monty_hall', 'inferP.R:139', inferP(
    target = P(car2  |  you1 & host3 & I),
    P(car1 & car2  |  I) == 0,
    P(car1 & car3  |  I) == 0,
    P(car2 & car3  |  I) == 0,
    P(car1 + car2 + car3  |  I) == 1,
    P(host1 & host2 | I) == 0,
    P(host1 & host3 | I) == 0,
    P(host2 & host3 | I) == 0,
    P(host1 + host2 + host3  |  I) == 1,
    P(host1  |  you1 & I) == 0,
    P(host2  |  car2 & I) == 0,
    P(host3  |  car3 & I) == 0,
    P(car1  |  I) == P(car2  |  I),
    P(car2  |  I) == P(car3  |  I),
    P(car1  |  you1 & I) == P(car2  |  you1 & I),
    P(car2  |  you1 & I) == P(car3  |  you1 & I),
    P(host2  |  you1 & car1 & I) == P(host3  |  you1 & car1 & I)
))

## ---------------------------------------------------------------
## Save
## ---------------------------------------------------------------

out <- file.path(here, 'expected.csv')
write.csv(results, out, row.names = FALSE, quote = FALSE)
cat('\nSaved', nrow(results), 'results to', out, '\n')
