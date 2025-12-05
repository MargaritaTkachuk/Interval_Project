

#ifndef INTERVAL_H
#define INTERVAL_H

#include <stdio.h>
#include <stdbool.h>

typedef enum {
    END_FINITE = 0,
    END_NEG_INF = 1,
    END_POS_INF = 2
} EndType;

/* type_interval: bit flags for left and right end:
 * left: END_NEG_INF (1), right: END_POS_INF (2)
 */

typedef struct {
    double a; /* left */
    double b; /* right */
    int type_interval; /* flags: END_NEG_INF|END_POS_INF or 0 */
} Interval;

/* Set of non-overlapping intervals */
typedef struct {
    Interval *arr;
    size_t n;
    size_t capacity;
} SetIntervals;

/* Quadratic inequality */
typedef enum {
    GT, LT, GE, LE, EQ, NE
} IneqType;

typedef struct {
    double a,b,c;
    IneqType type;
} QuadraticIneq;

/* --- Interval functions --- */
void interval_print(const Interval *I, FILE *out);
void interval_read_console(Interval *I);
bool interval_is_empty(const Interval *I);
Interval interval_intersection(const Interval *A, const Interval *B);
bool interval_overlaps(const Interval *A, const Interval *B);
int interval_compare(const Interval *A, const Interval *B); /* by left end */
Interval interval_make_neginf_posinf(); /* entire real line */

/* --- SetIntervals functions --- */
void set_init(SetIntervals *S);
void set_free(SetIntervals *S);
void set_add_interval(SetIntervals *S, Interval I); /* merges as needed */
void set_normalize(SetIntervals *S);
void set_print(const SetIntervals *S, FILE *out);
SetIntervals set_union(const SetIntervals *A, const SetIntervals *B);
SetIntervals set_intersection(const SetIntervals *A, const SetIntervals *B);
SetIntervals set_difference(const SetIntervals *A, const SetIntervals *B);
double set_length(const SetIntervals *S);

/* --- Quadratic inequality --- */
SetIntervals solve_quadratic_ineq(const QuadraticIneq *q);

/* I/O helpers for file */
bool load_intervals_from_file(SetIntervals *S, const char *fname);
bool save_intervals_to_file(const SetIntervals *S, const char *fname);

#endif /* INTERVAL_H */
// Interval task — header file
