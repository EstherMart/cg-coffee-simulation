#include <iostream>

#include "math/Vec3.h"

int main() {
    // TODO: montar cena, camera, luzes e chamar o ray caster (ver README).
    Vec3 v(1, 2, 3);
    std::cout << "cg-coffee-simulation | |v| = " << length(v) << "\n";
    return 0;
}
