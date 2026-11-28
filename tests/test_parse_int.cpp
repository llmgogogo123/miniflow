#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

bool parse_int(std::string_view s, int& out);

int main() {
    int x = 0;

    assert(parse_int("120", x) && x == 120);
    assert(parse_int("0", x) && x == 0);
    assert(parse_int("-5", x) && x == -5);
    assert(parse_int("2147483647", x) && x == 2147483647);
    assert(parse_int("-2147483648", x) && x == std::numeric_limits<int>::min());

    assert(!parse_int("", x));
    assert(!parse_int("-", x));
    assert(!parse_int("12x", x));
    assert(!parse_int("abc", x));
    assert(!parse_int("2147483648", x));
    assert(!parse_int("-2147483649", x));

    std::puts("parse_int OK");
}