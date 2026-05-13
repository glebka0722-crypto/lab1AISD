#include "mtf.h"

#include <algorithm>
#include <array>

using namespace std;

vector<uint8_t> mtfEncode(const vector<uint8_t>& input) {
    vector<uint8_t> output;
    output.reserve(input.size());

    vector<uint8_t> alphabet(256);

    for (int i = 0; i < 256; ++i) {
        alphabet[i] = static_cast<uint8_t>(i);
    }

    for (uint8_t byte : input) {
        auto it = find(alphabet.begin(), alphabet.end(), byte);

        const uint8_t index = static_cast<uint8_t>(distance(alphabet.begin(), it));
        output.push_back(index);

        alphabet.erase(it);
        alphabet.insert(alphabet.begin(), byte);
    }

    return output;
}

vector<uint8_t> mtfDecode(const vector<uint8_t>& input) {
    vector<uint8_t> output;
    output.reserve(input.size());

    vector<uint8_t> alphabet(256);

    for (int i = 0; i < 256; ++i) {
        alphabet[i] = static_cast<uint8_t>(i);
    }

    for (uint8_t index : input) {
        const uint8_t value = alphabet[index];
        output.push_back(value);

        alphabet.erase(alphabet.begin() + index);
        alphabet.insert(alphabet.begin(), value);
    }

    return output;
}