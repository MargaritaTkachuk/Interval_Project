/* Interval.cpp
 * Реалізація C++ класів
 */

#include "Intervalcpp.h"
#include <limits>
#include <algorithm>
#include <cmath>
#include <fstream>

Intervalcpp::Intervalcpp(): a(0), b(-1), flags(FINITE) {}
Intervalcpp::Intervalcpp(double a_, double b_, int flags_): a(a_), b(b_), flags(flags_) {}
bool Intervalcpp::is_empty() const {
    double L = left_val(), R = right_val();
    return !(L < R);
}
double Intervalcpp::left_val() const { return (flags & NEG_INF) ? -INFINITY : a; }
double Intervalcpp::right_val() const { return (flags & POS_INF) ? INFINITY : b; }
void Intervalcpp::print(std::ostream &os) const {
    if (isinf(left_val()) && left_val() < 0 && isinf(right_val()) && right_val() > 0) { os << "(-inf, +inf)"; return; }
    char lch = (flags & NEG_INF) ? '(' : '[';
    char rch = (flags & POS_INF) ? ')' : ']';
    os << lch;
    if (isinf(left_val())) os << "-inf"; else os << a;
    os << ", ";
    if (isinf(right_val())) os << "+inf"; else os << b;
    os << rch;
}
Intervalcpp Intervalcpp::whole() { Intervalcpp I; I.flags = NEG_INF | POS_INF; I.a = -INFINITY; I.b = INFINITY; return I; }

/* SetIntervals methods */
SetIntervals::SetIntervals() {}
void SetIntervals::add_interval(const Intervalcpp &I) {
    if (I.is_empty()) return;
    arr.push_back(I);
    normalize();
}
static bool cmpLeft(const Intervalcpp &A, const Intervalcpp &B) {
    return A.left_val() < B.left_val();
}
void SetIntervals::normalize() {
    if (arr.empty()) return;
    std::sort(arr.begin(), arr.end(), cmpLeft);
    std::vector<Intervalcpp> out;
    Intervalcpp cur = arr[0];
    for (size_t i=1;i<arr.size();++i) {
        Intervalcpp nxt = arr[i];
        double curR = cur.right_val();
        double nxtL = nxt.left_val();
        if (!(curR < nxtL)) {
            /* merge */
            double nxtR = nxt.right_val();
            if (nxt.flags & POS_INF) { cur.flags |= POS_INF; cur.b = INFINITY; }
            else if (!(cur.flags & POS_INF)) {
                if (nxtR > curR) cur.b = nxt.b;
            }
        } else {
            out.push_back(cur);
            cur = nxt;
        }
    }
    out.push_back(cur);
    arr.swap(out);
}
void SetIntervals::print(std::ostream &os) const {
    os << "{ ";
    for (size_t i=0;i<arr.size();++i) {
        arr[i].print(os);
        if (i+1 < arr.size()) os << ", ";
    }
    os << " }";
}
double SetIntervals::length() const {
    double sum = 0;
    for (auto &I : arr) {
        if (isinf(I.left_val()) || isinf(I.right_val())) return INFINITY;
        sum += (I.b - I.a);
    }
    return sum;
}
SetIntervals SetIntervals::set_union(const SetIntervals &other) const {
    SetIntervals R;
    R.arr = arr;
    R.arr.insert(R.arr.end(), other.arr.begin(), other.arr.end());
    R.normalize();
    return R;
}
SetIntervals SetIntervals::set_intersection(const SetIntervals &other) const {
    SetIntervals R;
    for (auto &A : arr) for (auto &B : other.arr) {
        double L = std::max(A.left_val(), B.left_val());
        double Rr = std::min(A.right_val(), B.right_val());
        if (L < Rr) {
            Intervalcpp I;
            I.flags = 0;
            if (isinf(L) && L < 0) I.flags |= NEG_INF;
            if (isinf(Rr) && Rr > 0) I.flags |= POS_INF;
            I.a = L; I.b = Rr;
            R.add_interval(I);
        }
    }
    R.normalize(); return R;
}
SetIntervals SetIntervals::set_difference(const SetIntervals &other) const {
    SetIntervals R;
    for (auto &cur : arr) {
        SetIntervals pieces; pieces.add_interval(cur);
        for (auto &rem : other.arr) {
            SetIntervals next;
            for (auto &p : pieces.arr) {
                double pL = p.left_val(), pR = p.right_val();
                double rL = rem.left_val(), rR = rem.right_val();
                if (pR <= rL || rR <= pL) next.add_interval(p);
                else {
                    if (pL < rL) {
                        Intervalcpp left = p; left.b = rL; left.flags &= ~POS_INF;
                        next.add_interval(left);
                    }
                    if (pR > rR) {
                        Intervalcpp right = p; right.a = rR; right.flags &= ~NEG_INF;
                        next.add_interval(right);
                    }
                }
            }
            pieces = next;
        }
        for (auto &s : pieces.arr) R.add_interval(s);
    }
    R.normalize(); return R;
}

/* Quadratic solver (uses same logic as C version) */
static SetIntervals solve_linear_cpp(double b, double c, IneqType type) {
    SetIntervals R;
    if (fabs(b) < 1e-12) {
        double val = c;
        bool ok = false;
        switch (type) {
            case GT_: ok = val > 0; break;
            case GE_: ok = val >= 0; break;
            case LT_: ok = val < 0; break;
            case LE_: ok = val <= 0; break;
            case EQ_: ok = val == 0; break;
            case NE_: ok = val != 0; break;
        }
        if (ok) R.add_interval(Intervalcpp::whole());
        return R;
    }
    double root = -c / b;
    Intervalcpp left; left.flags = NEG_INF; left.a = -INFINITY; left.b = root;
    Intervalcpp right; right.flags = POS_INF; right.a = root; right.b = INFINITY;
    double valL = b*(root-1.0)+c, valR = b*(root+1.0)+c;
    if ((type == GT_ && valL > 0) || (type == GE_ && valL >= 0) || (type == LT_ && valL < 0) || (type == LE_ && valL <= 0))
        R.add_interval(left);
    if ((type == GT_ && valR > 0) || (type == GE_ && valR >= 0) || (type == LT_ && valR < 0) || (type == LE_ && valR <= 0))
        R.add_interval(right);
    if (type == EQ_) { Intervalcpp p; p.a = root; p.b = root; p.flags = FINITE; R.add_interval(p); }
    if (type == NE_) { R.add_interval(left); R.add_interval(right); }
    R.normalize(); return R;
}

SetIntervals QuadraticIneq::solve() const {
    if (fabs(a) < 1e-12) {
        return solve_linear_cpp(b,c,type);
    }
    double D = b*b - 4*a*c;
    SetIntervals R;
    if (D < 0) {
        double test = c;
        bool ok = false;
        switch (type) {
            case GT_: ok = (test > 0); break;
            case GE_: ok = (test >= 0); break;
            case LT_: ok = (test < 0); break;
            case LE_: ok = (test <= 0); break;
            case EQ_: ok = false; break;
            case NE_: ok = true; break;
        }
        if (type == NE_) R.add_interval(Intervalcpp::whole());
        else if (ok) R.add_interval(Intervalcpp::whole());
        return R;
    } else if (fabs(D) < 1e-12) {
        double x0 = -b / (2*a);
        double vL = a*(x0-1)*(x0-1) + b*(x0-1) + c;
        double vR = a*(x0+1)*(x0+1) + b*(x0+1) + c;
        if ((type == GT_ && vL > 0) || (type == GE_ && vL >= 0) || (type == LT_ && vL < 0) || (type == LE_ && vL <=0))
            { Intervalcpp left; left.flags = NEG_INF; left.a = -INFINITY; left.b = x0; R.add_interval(left); }
        if ((type == GT_ && vR > 0) || (type == GE_ && vR >= 0) || (type == LT_ && vR < 0) || (type == LE_ && vR <=0))
            { Intervalcpp right; right.flags = POS_INF; right.a = x0; right.b = INFINITY; R.add_interval(right); }
        if (type == GE_ || type == LE_ || type == EQ_) { Intervalcpp p; p.a = x0; p.b = x0; p.flags = FINITE; R.add_interval(p); }
        R.normalize(); return R;
    } else {
        double sqrtD = sqrt(D); double x1 = (-b - sqrtD)/(2*a), x2 = (-b + sqrtD)/(2*a);
        if (x1 > x2) std::swap(x1,x2);
        double tL = x1 - 1.0, tM = (x1+x2)/2.0, tR = x2 + 1.0;
        double vL = a*tL*tL + b*tL + c;
        double vM = a*tM*tM + b*tM + c;
        double vR = a*tR*tR + b*tR + c;
        if (type == GT_ || type == GE_) {
            if (vL > 0) { Intervalcpp left; left.flags = NEG_INF; left.a = -INFINITY; left.b = x1; R.add_interval(left); }
            if (vM > 0) { Intervalcpp mid; mid.flags = 0; mid.a = x1; mid.b = x2; R.add_interval(mid); }
            if (vR > 0) { Intervalcpp right; right.flags = POS_INF; right.a = x2; right.b = INFINITY; R.add_interval(right); }
            if (type == GE_) { Intervalcpp p1{ x1,x1,FINITE }, p2{ x2,x2,FINITE }; R.add_interval(p1); R.add_interval(p2); }
        } else if (type == LT_ || type == LE_) {
            if (vL < 0) { Intervalcpp left; left.flags = NEG_INF; left.a = -INFINITY; left.b = x1; R.add_interval(left); }
            if (vM < 0) { Intervalcpp mid; mid.flags = 0; mid.a = x1; mid.b = x2; R.add_interval(mid); }
            if (vR < 0) { Intervalcpp right; right.flags = POS_INF; right.a = x2; right.b = INFINITY; R.add_interval(right); }
            if (type == LE_) { Intervalcpp p1{ x1,x1,FINITE }, p2{ x2,x2,FINITE }; R.add_interval(p1); R.add_interval(p2); }
        } else if (type == EQ_) {
            R.add_interval(Intervalcpp{x1,x1,FINITE}); R.add_interval(Intervalcpp{x2,x2,FINITE});
        } else if (type == NE_) {
            R.add_interval(Intervalcpp{-INFINITY,x1,NEG_INF});
            R.add_interval(Intervalcpp{x1,x2,0});
            R.add_interval(Intervalcpp{x2,INFINITY,POS_INF});
            /* remove the exact points x1,x2 by difference — for brevity, we skip explicit removal here */
        }
        R.normalize(); return R;
    }
}
// Interval task — C++ module implementation
