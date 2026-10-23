#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Verificacao minima: aborta o teste com a linha que falhou.
#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            std::fprintf(stderr, "%s:%d: falhou: %s\n", __FILE__, __LINE__, #condition); \
            std::exit(1);                                                         \
        }                                                                         \
    } while (0)

#define CHECK_NEAR(a, b) CHECK(std::abs((a) - (b)) < 1e-6)
