#pragma once
#include <stdexcept>

class Calculator {
public:
    int add(int a, int b) { return a + b; }
    int sub(int a, int b) { return a - b; }
    int mul(int a, int b) { return a * b; }
    double div(double a, double b) {
        if (b == 0.0) throw std::invalid_argument("Division by zero");
        return a / b;
    }
};
