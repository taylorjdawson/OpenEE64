#include <cassert>
#include <climits>
#include <initializer_list>
#include "interval.inc"

int main()
{
    for (unsigned long n : {1UL, 14UL, 15UL, 27UL}) {
        for (unsigned long i = 0; i < n; ++i)
            for (unsigned long j = i; j < n; ++j) {
                auto first = i;
                assert(PGSEpochSpan(first, j, n) == original(i, j));
                assert(first == i);
            }
        auto first = n;
        assert(PGSEpochSpan(first, 0, n) == 1 && first == 0);
        first = ULONG_MAX;
        assert(PGSEpochSpan(first, ULONG_MAX, n) == 1 && first == n - 1);
        first = 0;
        assert(PGSEpochSpan(first, ULONG_MAX, n) == n && first == 0);
    }
    unsigned long first = 13;
    assert(PGSEpochSpan(first, 14, 14) == 1 && first == 13);
    assert(PGSEpochSpan(first, 14, 15) == 2 && first == 13);
    assert(!PGSEpochSpan(first, 1, 0) && !PGSEpochSpan(first, 1, -1));
}
