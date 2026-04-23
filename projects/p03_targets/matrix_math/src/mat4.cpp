#include "mat4.h"

Mat4 Mat4::identity() {
    Mat4 m;
    m.data[0]=1; m.data[5]=1; m.data[10]=1; m.data[15]=1;
    return m;
}

Mat4 Mat4::scale(float s) {
    Mat4 m;
    m.data[0]=s; m.data[5]=s; m.data[10]=s; m.data[15]=1;
    return m;
}

Vec3 Mat4::transform(const Vec3& v) const {
    return {
        data[0]*v.x + data[1]*v.y + data[2]*v.z,
        data[4]*v.x + data[5]*v.y + data[6]*v.z,
        data[8]*v.x + data[9]*v.y + data[10]*v.z
    };
}

std::ostream& operator<<(std::ostream& os, const Mat4& m) {
    os << "Mat4[\n";
    for (int i = 0; i < 4; ++i) {
        os << "  ";
        for (int j = 0; j < 4; ++j) os << m.data[i*4+j] << " ";
        os << "\n";
    }
    return os << "]";
}
