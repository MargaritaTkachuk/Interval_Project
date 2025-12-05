

#include "Interval.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

static double left_val(const Interval *I) {
    if (I->type_interval & END_NEG_INF) return -INFINITY;
    return I->a;
}
static double right_val(const Interval *I) {
    if (I->type_interval & END_POS_INF) return INFINITY;
    return I->b;
}

void interval_print(const Interval *I, FILE *out) {
    double L = left_val(I), R = right_val(I);
    char lch = (I->type_interval & END_NEG_INF) ? '(' : '[';
    char rch = (I->type_interval & END_POS_INF) ? ')' : ']';
    if (isinf(L) && L < 0 && isinf(R) && R > 0) {
        fprintf(out, "(-inf, +inf)");
        return;
    }
    fprintf(out, "%c", lch);
    if (isinf(L)) fprintf(out, "-inf");
    else fprintf(out, "%g", I->a);
    fprintf(out, ", ");
    if (isinf(R)) fprintf(out, "+inf");
    else fprintf(out, "%g", I->b);
    fprintf(out, "%c", rch);
}

void interval_read_console(Interval *I) {
    printf("Введіть інтервал у форматі: a b flags\n");
    printf("flags: 0 - обидва скінченні, 1 - лівий = -inf, 2 - правий = +inf, 3 - обидва\n");
    int flags;
    double a,b;
    if (scanf("%lf %lf %d", &a, &b, &flags) != 3) {
        printf("Неправильний ввід\n");
        I->type_interval = 0; I->a = 0; I->b = 0;
        return;
    }
    I->type_interval = flags;
    if (!(flags & END_NEG_INF)) I->a = a; else I->a = -INFINITY;
    if (!(flags & END_POS_INF)) I->b = b; else I->b = INFINITY;
}

bool interval_is_empty(const Interval *I) {
    double L = left_val(I), R = right_val(I);
    return !(L < R);
}

Interval interval_make_neginf_posinf() {
    Interval I;
    I.type_interval = END_NEG_INF | END_POS_INF;
    I.a = -INFINITY; I.b = INFINITY;
    return I;
}

int interval_compare(const Interval *A, const Interval *B) {
    double la = left_val(A), lb = left_val(B);
    if (la < lb) return -1;
    if (la > lb) return 1;
    return 0;
}

bool interval_overlaps(const Interval *A, const Interval *B) {
    double aL = left_val(A), aR = right_val(A);
    double bL = left_val(B), bR = right_val(B);
    return !(aR <= bL || bR <= aL); /* strict: touching endpoints considered non-overlap */
}

Interval interval_intersection(const Interval *A, const Interval *B) {
    Interval R;
    int left_inf = 0, right_inf = 0;
    double aL = left_val(A), aR = right_val(A);
    double bL = left_val(B), bR = right_val(B);
    double L = (aL > bL) ? aL : bL;
    double Rv = (aR < bR) ? aR : bR;
    R.type_interval = 0;
    if (isinf(L) && L < 0) R.type_interval |= END_NEG_INF;
    if (isinf(Rv) && Rv > 0) R.type_interval |= END_POS_INF;
    R.a = L; R.b = Rv;
    if (interval_is_empty(&R)) {
        /* represent empty interval by a==b */
        R.a = 0; R.b = -1; R.type_interval = 0;
    }
    return R;
}

/* --- SetIntervals implementation --- */

void set_init(SetIntervals *S) {
    S->n = 0; S->capacity = 8;
    S->arr = (Interval*)malloc(S->capacity * sizeof(Interval));
}

void set_free(SetIntervals *S) {
    if (S->arr) free(S->arr);
    S->arr = NULL; S->n = 0; S->capacity = 0;
}

static void set_ensure_capacity(SetIntervals *S) {
    if (S->n >= S->capacity) {
        S->capacity *= 2;
        S->arr = (Interval*)realloc(S->arr, S->capacity * sizeof(Interval));
    }
}

/* Add and merge */
void set_add_interval(SetIntervals *S, Interval I) {
    if (interval_is_empty(&I)) return;
    set_ensure_capacity(S);
    /* insert keeping sorted by left */
    size_t i = 0;
    while (i < S->n && interval_compare(&S->arr[i], &I) < 0) i++;
    /* shift right */
    for (size_t j = S->n; j > i; --j) S->arr[j] = S->arr[j-1];
    S->arr[i] = I; S->n++;
    set_normalize(S);
}

int cmp_interval_ptr(const void *p1, const void *p2) {
    const Interval *A = (const Interval*)p1;
    const Interval *B = (const Interval*)p2;
    double la = (A->type_interval & END_NEG_INF) ? -INFINITY : A->a;
    double lb = (B->type_interval & END_NEG_INF) ? -INFINITY : B->a;
    if (la < lb) return -1;
    if (la > lb) return 1;
    return 0;
}

void set_normalize(SetIntervals *S) {
    if (S->n == 0) return;
    /* sort by left */
    qsort(S->arr, S->n, sizeof(Interval), cmp_interval_ptr);
    size_t write = 0;
    Interval cur = S->arr[0];
    for (size_t i = 1; i < S->n; ++i) {
        Interval next = S->arr[i];
        /* if overlap or touch, merge */
        double curR = (cur.type_interval & END_POS_INF) ? INFINITY : cur.b;
        double nextL = (next.type_interval & END_NEG_INF) ? -INFINITY : next.a;
        if (!(curR < nextL)) { /* overlapping or touching */
            double newR = curR;
            if (next.type_interval & END_POS_INF) {
                cur.type_interval |= END_POS_INF;
                cur.b = INFINITY;
            } else {
                if (isfinite(newR)) {
                    if (next.b > newR) cur.b = next.b;
                }
            }
        } else {
            S->arr[write++] = cur;
            cur = next;
        }
    }
    S->arr[write++] = cur;
    S->n = write;
}

/* Print set */
void set_print(const SetIntervals *S, FILE *out) {
    fprintf(out, "{ ");
    for (size_t i = 0; i < S->n; ++i) {
        interval_print(&S->arr[i], out);
        if (i + 1 < S->n) fprintf(out, ", ");
    }
    fprintf(out, " }\n");
}

/* Helper create copy */
static SetIntervals set_copy(const SetIntervals *A) {
    SetIntervals R;
    set_init(&R);
    for (size_t i = 0; i < A->n; ++i) set_add_interval(&R, A->arr[i]);
    return R;
}

SetIntervals set_union(const SetIntervals *A, const SetIntervals *B) {
    SetIntervals R;
    set_init(&R);
    for (size_t i = 0; i < A->n; ++i) set_add_interval(&R, A->arr[i]);
    for (size_t i = 0; i < B->n; ++i) set_add_interval(&R, B->arr[i]);
    set_normalize(&R);
    return R;
}

SetIntervals set_intersection(const SetIntervals *A, const SetIntervals *B) {
    SetIntervals R;
    set_init(&R);
    for (size_t i = 0; i < A->n; ++i) {
        for (size_t j = 0; j < B->n; ++j) {
            Interval I = interval_intersection(&A->arr[i], &B->arr[j]);
            if (!interval_is_empty(&I)) set_add_interval(&R, I);
        }
    }
    set_normalize(&R);
    return R;
}

/* A \ B */
SetIntervals set_difference(const SetIntervals *A, const SetIntervals *B) {
    SetIntervals R;
    set_init(&R);
    for (size_t i = 0; i < A->n; ++i) {
        /* start with this interval as list of pieces (initially one piece) */
        Interval piece = A->arr[i];
        SetIntervals pieces;
        set_init(&pieces);
        set_add_interval(&pieces, piece);
        for (size_t j = 0; j < B->n && pieces.n > 0; ++j) {
            Interval rem = B->arr[j];
            /* for each piece, subtract rem */
            SetIntervals nextPieces; set_init(&nextPieces);
            for (size_t p = 0; p < pieces.n; ++p) {
                Interval cur = pieces.arr[p];
                double curL = left_val(&cur), curR = right_val(&cur);
                double remL = left_val(&rem), remR = right_val(&rem);
                /* no overlap -> keep cur */
                if (curR <= remL || remR <= curL) {
                    set_add_interval(&nextPieces, cur);
                } else {
                    /* overlap exists -> may produce up to two intervals */
                    if (curL < remL) {
                        Interval leftPart = cur;
                        leftPart.b = remL;
                        leftPart.type_interval &= ~END_POS_INF;
                        if (isinf(remL)) leftPart.type_interval |= END_POS_INF; /* unlikely */
                        set_add_interval(&nextPieces, leftPart);
                    }
                    if (curR > remR) {
                        Interval rightPart = cur;
                        rightPart.a = remR;
                        rightPart.type_interval &= ~END_NEG_INF;
                        set_add_interval(&nextPieces, rightPart);
                    }
                }
            }
            set_free(&pieces);
            pieces = nextPieces;
        }
        /* append remaining pieces to R */
        for (size_t p = 0; p < pieces.n; ++p) set_add_interval(&R, pieces.arr[p]);
        set_free(&pieces);
    }
    set_normalize(&R);
    return R;
}

double set_length(const SetIntervals *S) {
    double sum = 0.0;
    for (size_t i = 0; i < S->n; ++i) {
        double L = left_val(&S->arr[i]), R = right_val(&S->arr[i]);
        if (isinf(L) || isinf(R)) return INFINITY;
        sum += (R - L);
    }
    return sum;
}

/* File IO format (simple text):
 * First line: count
 * Then each line: a b flags (flags: as in read_console)
 */
bool load_intervals_from_file(SetIntervals *S, const char *fname) {
    FILE *f = fopen(fname, "r");
    if (!f) return false;
    set_init(S);
    size_t cnt;
    if (fscanf(f, "%zu", &cnt) != 1) { fclose(f); return false; }
    for (size_t i = 0; i < cnt; ++i) {
        double a,b; int flags;
        if (fscanf(f, "%lf %lf %d", &a, &b, &flags) != 3) break;
        Interval I;
        I.type_interval = flags;
        if (!(flags & END_NEG_INF)) I.a = a; else I.a = -INFINITY;
        if (!(flags & END_POS_INF)) I.b = b; else I.b = INFINITY;
        set_add_interval(S, I);
    }
    fclose(f);
    return true;
}

bool save_intervals_to_file(const SetIntervals *S, const char *fname) {
    FILE *f = fopen(fname, "w");
    if (!f) return false;
    fprintf(f, "%zu\n", S->n);
    for (size_t i = 0; i < S->n; ++i) {
        Interval I = S->arr[i];
        int flags = I.type_interval;
        double a = (I.type_interval & END_NEG_INF) ? 0.0 : I.a;
        double b = (I.type_interval & END_POS_INF) ? 0.0 : I.b;
        fprintf(f, "%g %g %d\n", a, b, flags);
    }
    fclose(f);
    return true;
}

/* Solve quadratic inequality */
static SetIntervals solve_linear(double b, double c, IneqType type) {
    SetIntervals R; set_init(&R);
    /* b x + c (inequality depends on type) */
    if (b == 0) {
        double val = c;
        bool ok = false;
        switch (type) {
            case GT: ok = (val > 0); break;
            case GE: ok = (val >= 0); break;
            case LT: ok = (val < 0); break;
            case LE: ok = (val <= 0); break;
            case EQ: ok = (val == 0); break;
            case NE: ok = (val != 0); break;
        }
        if (ok) set_add_interval(&R, interval_make_neginf_posinf());
        return R;
    }
    double root = -c / b;
    /* sign of b determines direction */
    /* check intervals (-inf,root), {root}, (root,inf) */
    Interval left = { .a = -INFINITY, .b = root, .type_interval = END_NEG_INF };
    Interval right = { .a = root, .b = INFINITY, .type_interval = END_POS_INF };
    /* pick depending on type and sign */
    if (type == GT || type == GE || type == LT || type == LE) {
        /* test a point in left and right */
        double testL = root - 1.0;
        double testR = root + 1.0;
        double valL = b*testL + c;
        double valR = b*testR + c;
        if ((type == GT && valL > 0) || (type == GE && valL >= 0) || (type == LT && valL < 0) || (type == LE && valL <=0))
            set_add_interval(&R, left);
        if ((type == GT && valR > 0) || (type == GE && valR >= 0) || (type == LT && valR < 0) || (type == LE && valR <=0))
            set_add_interval(&R, right);
        if ((type == GE || type == LE || type == EQ) && b*root + c == 0) {
            if (type == GE || type == LE || type == EQ) {
                /* include root as degenerate interval? We'll include as a tiny closed point represented by [root,root] with finite flags */
                if (type == GE || type == LE || type == EQ) {
                    Interval p = { .a = root, .b = root, .type_interval = 0 };
                    if (type == EQ) set_add_interval(&R, p);
                    else if (type == GE || type == LE) set_add_interval(&R, p); /* conservative */
                }
            }
        }
    } else if (type == EQ) {
        Interval p = { .a = root, .b = root, .type_interval = 0 };
        set_add_interval(&R, p);
    } else if (type == NE) {
        /* all reals except root */
        set_add_interval(&R, left);
        set_add_interval(&R, right);
    }
    set_normalize(&R);
    return R;
}

SetIntervals solve_quadratic_ineq(const QuadraticIneq *q) {
    SetIntervals R; set_init(&R);
    double a = q->a, b = q->b, c = q->c;
    if (fabs(a) < 1e-12) {
        /* linear */
        return solve_linear(b, c, q->type);
    }
    /* find roots */
    double D = b*b - 4*a*c;
    if (D < 0) {
        /* quadratic has constant sign sign(a) everywhere */
        bool positive = (a > 0);
        double test = a*0*0 + b*0 + c;
        bool ok = false;
        switch (q->type) {
            case GT: ok = (test > 0); break;
            case GE: ok = (test >= 0); break;
            case LT: ok = (test < 0); break;
            case LE: ok = (test <= 0); break;
            case EQ: ok = false; break;
            case NE: ok = true; break;
        }
        if (q->type == NE) {
            set_add_interval(&R, interval_make_neginf_posinf());
        } else if (ok) {
            set_add_interval(&R, interval_make_neginf_posinf());
        }
        return R;
    } else if (fabs(D) < 1e-12) {
        double x0 = -b / (2*a);
        /* sign is a, with single root */
        if (q->type == EQ) {
            Interval p = { .a = x0, .b = x0, .type_interval = 0 };
            set_add_interval(&R, p);
            return R;
        }
        /* For > or <: intervals are either (-inf, x0) and (x0, inf) depending on a and type */
        /* We'll test points */
        double leftTest = x0 - 1.0;
        double rightTest = x0 + 1.0;
        double valL = a*leftTest*leftTest + b*leftTest + c;
        double valR = a*rightTest*rightTest + b*rightTest + c;
        if ( (q->type == GT && valL > 0) || (q->type == GE && valL >= 0) || (q->type == LT && valL < 0) || (q->type == LE && valL <= 0)) {
            Interval left = { .a = -INFINITY, .b = x0, .type_interval = END_NEG_INF };
            set_add_interval(&R, left);
        }
        if ( (q->type == GT && valR > 0) || (q->type == GE && valR >= 0) || (q->type == LT && valR < 0) || (q->type == LE && valR <= 0)) {
            Interval right = { .a = x0, .b = INFINITY, .type_interval = END_POS_INF };
            set_add_interval(&R, right);
        }
        if (q->type == GE || q->type == LE) {
            Interval p = { .a = x0, .b = x0, .type_interval = 0 };
            set_add_interval(&R, p);
        }
        set_normalize(&R);
        return R;
    } else {
        double sqrtD = sqrt(D);
        double x1 = (-b - sqrtD) / (2*a);
        double x2 = (-b + sqrtD) / (2*a);
        if (x1 > x2) { double t=x1; x1=x2; x2=t; }
        /* intervals: (-inf,x1), (x1,x2), (x2,inf) */
        Interval left = { .a = -INFINITY, .b = x1, .type_interval = END_NEG_INF };
        Interval mid  = { .a = x1, .b = x2, .type_interval = 0 };
        Interval right = { .a = x2, .b = INFINITY, .type_interval = END_POS_INF };
        /* test each */
        double tL = x1 - 1.0, tM = (x1+x2)/2.0, tR = x2 + 1.0;
        double vL = a*tL*tL + b*tL + c;
        double vM = a*tM*tM + b*tM + c;
        double vR = a*tR*tR + b*tR + c;
        switch (q->type) {
            case GT:
                if (vL > 0) set_add_interval(&R, left);
                if (vM > 0) set_add_interval(&R, mid);
                if (vR > 0) set_add_interval(&R, right);
                break;
            case GE:
                if (vL > 0) set_add_interval(&R, left);
                if (vM > 0) set_add_interval(&R, mid);
                if (vR > 0) set_add_interval(&R, right);
                /* include roots */
                {
                    Interval p1 = { .a = x1, .b = x1, .type_interval = 0 };
                    Interval p2 = { .a = x2, .b = x2, .type_interval = 0 };
                    set_add_interval(&R, p1); set_add_interval(&R, p2);
                }
                break;
            case LT:
                if (vL < 0) set_add_interval(&R, left);
                if (vM < 0) set_add_interval(&R, mid);
                if (vR < 0) set_add_interval(&R, right);
                break;
            case LE:
                if (vL < 0) set_add_interval(&R, left);
                if (vM < 0) set_add_interval(&R, mid);
                if (vR < 0) set_add_interval(&R, right);
                {
                    Interval p1 = { .a = x1, .b = x1, .type_interval = 0 };
                    Interval p2 = { .a = x2, .b = x2, .type_interval = 0 };
                    set_add_interval(&R, p1); set_add_interval(&R, p2);
                }
                break;
            case EQ:
                {
                    Interval p1 = { .a = x1, .b = x1, .type_interval = 0 };
                    Interval p2 = { .a = x2, .b = x2, .type_interval = 0 };
                    set_add_interval(&R, p1); set_add_interval(&R, p2);
                }
                break;
            case NE:
                /* all except roots */
                set_add_interval(&R, left);
                set_add_interval(&R, mid);
                set_add_interval(&R, right);
                /* remove exactly the points x1,x2 */
                /* We'll remove closed points by subtracting them */
                {
                    SetIntervals rem; set_init(&rem);
                    Interval p1 = { .a = x1, .b = x1, .type_interval = 0 };
                    Interval p2 = { .a = x2, .b = x2, .type_interval = 0 };
                    set_add_interval(&rem, p1); set_add_interval(&rem, p2);
                    SetIntervals tmp = set_difference(&R, &rem);
                    set_free(&R); R = tmp;
                    set_free(&rem);
                }
                break;
        }
        set_normalize(&R);
        return R;
    }
}
// Interval task — module implementation
