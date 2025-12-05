

#ifndef INTERVALCPP_H
#define INTERVALCPP_H

#include <vector>
#include <iostream>

enum EndType { FINITE = 0, NEG_INF = 1, POS_INF = 2 };

struct Intervalcpp {
    double a;
    double b;
    int flags; // NEG_INF | POS_INF
    Intervalcpp();
    Intervalcpp(double a_, double b_, int flags_ = 0);
    bool is_empty() const;
    double left_val() const;
    double right_val() const;
    void print(std::ostream &os) const;
    static Intervalcpp whole();
};

class SetIntervals {
public:
    std::vector<Intervalcpp> arr;
    SetIntervals();
    void add_interval(const Intervalcpp &I);
    void normalize();
    void print(std::ostream &os) const;
    double length() const;
    SetIntervals set_union(const SetIntervals &other) const;
    SetIntervals set_intersection(const SetIntervals &other) const;
    SetIntervals set_difference(const SetIntervals &other) const;
};

enum IneqType { GT_, LT_, GE_, LE_, EQ_, NE_ };

struct QuadraticIneq {
    double a,b,c;
    IneqType type;
    SetIntervals solve() const;
};

#endif // INTERVAL_H
// Interval task — C++ header file
