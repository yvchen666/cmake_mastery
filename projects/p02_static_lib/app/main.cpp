#include <iostream>
#include "strutils.h"

int main() {
    std::string s = "  Hello, CMake World!  ";
    std::cout << "Original:  '" << s << "'\n";
    std::cout << "Trimmed:   '" << strutils::trim(s) << "'\n";
    std::cout << "Uppercase: '" << strutils::to_upper(strutils::trim(s)) << "'\n";
    std::cout << "Lowercase: '" << strutils::to_lower(strutils::trim(s)) << "'\n";
    return 0;
}
