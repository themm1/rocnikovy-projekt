#pragma once

#include <cmath>
#include <cstdint>

struct Fraction {
    int64_t numerator = 0;
    int64_t denominator = 1;
};

inline Fraction make_alpha(double alpha, int64_t denominator = 100000) {
    Fraction f;
    f.denominator = denominator;
    f.numerator = (int64_t)llround(alpha * (double)denominator);
    return f;
}
