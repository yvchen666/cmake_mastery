#include <iostream>
#include "calculator.h"

int main() {
    Calculator c;
    std::cout << "3 + 4 = " << c.add(3, 4) << "\n";
    std::cout << "10 - 3 = " << c.sub(10, 3) << "\n";
    std::cout << "6 * 7 = " << c.mul(6, 7) << "\n";
    std::cout << "10 / 4 = " << c.div(10, 4) << "\n";
    return 0;
}
