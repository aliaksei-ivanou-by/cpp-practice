#include <algorithm>
#include <climits>
#include <iostream>
#include <random>
#include <vector>

using Values = std::vector<int>;
void bubblesort(int*, int);
void insertionsort(int*, int);
void shellsort(int*, int);
void mergeSort(Values&, int, int);
void quicksort(Values&, int, int);
void selectionSort(Values&);

int main() {
    std::vector<Values> cases = {
        {}, {1}, {2, 1}, {1, 2, 3}, {3, 2, 1}, {7, 7, 7},
        {INT_MAX, -1, 0, INT_MIN, -1, INT_MAX}
    };
    std::mt19937 engine(42);
    std::uniform_int_distribution<int> value(-20, 20);
    for (int size = 0; size <= 128; ++size) {
        Values input(size);
        std::generate(input.begin(), input.end(), [&] { return value(engine); });
        cases.push_back(input);
    }

    bool passed = true;
    for (const auto& input : cases) {
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        const int n = static_cast<int>(input.size());
        auto check = [&](const char* name, auto sort) {
            auto actual = input;
            sort(actual);
            if (actual != expected) {
                std::cerr << name << " failed for input:";
                for (int x : input) std::cerr << ' ' << x;
                std::cerr << '\n';
                passed = false;
            }
        };
        check("bubble", [n](Values& a) { bubblesort(a.data(), n); });
        check("insertion", [n](Values& a) { insertionsort(a.data(), n); });
        check("shell", [n](Values& a) { shellsort(a.data(), n); });
        check("merge", [n](Values& a) { mergeSort(a, 0, n - 1); });
        check("quick", [n](Values& a) { quicksort(a, 0, n - 1); });
        check("selection", selectionSort);
    }
    return passed ? 0 : 1;
}
