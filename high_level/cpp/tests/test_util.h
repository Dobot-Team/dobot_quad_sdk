// Minimal assertion helpers for the standalone C++ tests.
#pragma once

#include <cmath>
#include <cstdlib>
#include <iostream>

#define CHECK(cond)                                                          \
  do {                                                                       \
    if (!(cond)) {                                                           \
      std::cerr << __FILE__ << ":" << __LINE__ << " CHECK failed: " #cond    \
                << "\n";                                                     \
      std::exit(1);                                                          \
    }                                                                        \
  } while (0)

#define CHECK_NEAR(a, b, eps)                                                \
  do {                                                                       \
    const double _a = (a);                                                    \
    const double _b = (b);                                                    \
    if (std::fabs(_a - _b) > (eps)) {                                         \
      std::cerr << __FILE__ << ":" << __LINE__ << " CHECK_NEAR failed: "     \
                << _a << " vs " << _b << "\n";                               \
      std::exit(1);                                                          \
    }                                                                        \
  } while (0)

#define CHECK_THROW(expr)                                                    \
  do {                                                                       \
    bool _threw = false;                                                      \
    try {                                                                     \
      expr;                                                                   \
    } catch (...) {                                                           \
      _threw = true;                                                          \
    }                                                                        \
    if (!_threw) {                                                           \
      std::cerr << __FILE__ << ":" << __LINE__ << " expected throw: " #expr  \
                << "\n";                                                     \
      std::exit(1);                                                          \
    }                                                                        \
  } while (0)
