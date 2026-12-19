#pragma once

#include <cmath>
#include <cstdio>

inline int failures = 0;

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            std::printf("%s:%d: nije ispunjeno: %s\n", __FILE__, __LINE__, #condition);     \
            ++failures;                                                                     \
        }                                                                                   \
    } while (0)

#define CHECK_NEAR(actual, expected, tolerance)                                             \
    do {                                                                                    \
        const double a_ = (actual), e_ = (expected);                                        \
        if (!(std::fabs(a_ - e_) <= (tolerance))) {                                         \
            std::printf("%s:%d: %s = %.12g, ocekivano %.12g\n", __FILE__, __LINE__,         \
                        #actual, a_, e_);                                                   \
            ++failures;                                                                     \
        }                                                                                   \
    } while (0)

#define CHECK_THROWS(expression, exception)                                                 \
    do {                                                                                    \
        bool thrown_ = false;                                                               \
        try { expression; } catch (const exception&) { thrown_ = true; }                    \
        if (!thrown_) {                                                                     \
            std::printf("%s:%d: nema izuzetka: %s\n", __FILE__, __LINE__, #expression);     \
            ++failures;                                                                     \
        }                                                                                   \
    } while (0)

inline int report() {
    std::puts(failures == 0 ? "OK" : "NEUSPEH");
    return failures == 0 ? 0 : 1;
}
