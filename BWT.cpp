#include "bwt.h"

#include <algorithm>
#include <numeric>
#include <vector>

using namespace std;

BWTBlock bwtTransform(const vector<uint8_t>& input) {
    const size_t n = input.size();

    if (n == 0) {
        return {{}, 0};
    }

    vector<uint32_t> indices(n);

    iota(indices.begin(), indices.end(), 0);

    sort(indices.begin(), indices.end(),
         [&input, n](uint32_t a, uint32_t b) {
             for (size_t i = 0; i < n; ++i) {
                 uint8_t ca = input[(a + i) % n];
                 uint8_t cb = input[(b + i) % n];

                 if (ca != cb) {
                     return ca < cb;
                 }
             }

             return false;
         });

    uint32_t primaryIndex = 0;

    for (uint32_t i = 0; i < static_cast<uint32_t>(n); ++i) {
        if (indices[i] == 0) {
            primaryIndex = i;
            break;
        }
    }

    vector<uint8_t> transformed;
    transformed.reserve(n);

    for (uint32_t idx : indices) {
        transformed.push_back(input[(idx + n - 1) % n]);
    }

    return {move(transformed), primaryIndex};
}

vector<uint8_t> bwtInverse(const vector<uint8_t>& transformed,
                           uint32_t primaryIndex) {
    const size_t n = transformed.size();

    if (n == 0) {
        return {};
    }

    vector<pair<uint8_t, uint32_t>> table;
    table.reserve(n);

    for (uint32_t i = 0; i < static_cast<uint32_t>(n); ++i) {
        table.emplace_back(transformed[i], i);
    }

    stable_sort(table.begin(), table.end(),
                [](const auto& a, const auto& b) {
                    return a.first < b.first;
                });

    vector<uint32_t> next(n);

    for (uint32_t i = 0; i < static_cast<uint32_t>(n); ++i) {
        next[table[i].second] = i;
    }

    vector<uint8_t> output;
    output.reserve(n);

    uint32_t current = primaryIndex;

    for (size_t i = 0; i < n; ++i) {
        output.push_back(transformed[current]);
        current = next[current];
    }

    reverse(output.begin(), output.end());

    return output;
}