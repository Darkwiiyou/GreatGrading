#define GRADE_TEST
#include "../grades.cpp"
#include <cassert>

int main() {
    using namespace grades;
    Grade fine{.02f, 3.f, 0.f}, coarse{.05f, .25f, 0.f};
    for (int original : stock) {
        for (auto bad : {"stock", "nan", "inf", "", "0.5oops", "1e99999"})
            assert(stepsFor(bad, original, fine) == original);
        assert(stepsFor("0", original, fine) == 0);
        assert(stepsFor("-0.14", original, fine) == -7);
        assert(stepsFor("-0.14", original, coarse) == -3);
        assert(stepsFor("0.99", original, coarse) == 5);
        assert(stepsFor("-0.99", original, coarse) == -5);
    }
    for (int i = -150; i <= 150; ++i) {
        char text[64]{};
        std::to_chars(text, text + 63, i * fine.step);
        assert(stepsFor(text, 500, fine) == i);
    }
    puts("Grade conversion, defaults, malformed input and all 301 fine steps passed.");
}
