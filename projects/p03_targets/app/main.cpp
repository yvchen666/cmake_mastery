#include <iostream>
#include "mat4.h"
// vec3.h 通过传播链自动可见

int main() {
    Vec3 v(1.0f, 2.0f, 3.0f);
    std::cout << "Vec3: " << v << "\n";
    std::cout << "Length: " << v.length() << "\n";

    Mat4 s = Mat4::scale(2.0f);
    Vec3 scaled = s.transform(v);
    std::cout << "Scaled (x2): " << scaled << "\n";

    std::cout << "Identity:\n" << Mat4::identity();
    return 0;
}
