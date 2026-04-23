#pragma once
#include "vec3.h"
#include <array>
#include <iostream>

struct Mat4 {
    std::array<float, 16> data{};
    static Mat4 identity();
    static Mat4 scale(float s);
    Vec3 transform(const Vec3& v) const;
    friend std::ostream& operator<<(std::ostream& os, const Mat4& m);
};
