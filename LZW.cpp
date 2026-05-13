#include "lzw.h"

#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

vector<uint32_t> lzwEncode(const vector<uint8_t>& input,
                           size_t maxDictionarySize) {
    vector<uint32_t> output;

    if (input.empty()) {
        return output;
    }

    unordered_map<string, uint32_t> dict;

    for (uint32_t i = 0; i < 256; ++i) {
        dict[string(1, static_cast<char>(i))] = i;
    }

    uint32_t nextCode = 256;
    string current(1, static_cast<char>(input[0]));

    for (size_t i = 1; i < input.size(); ++i) {
        const char c = static_cast<char>(input[i]);
        string extended = current + c;

        auto it = dict.find(extended);

        if (it != dict.end()) {
            current = extended;
        } else {
            output.push_back(dict[current]);

            if (dict.size() < maxDictionarySize) {
                dict[extended] = nextCode++;
            }

            current = string(1, c);
        }
    }

    output.push_back(dict[current]);

    return output;
}

vector<uint8_t> lzwDecode(const vector<uint32_t>& codes,
                          size_t maxDictionarySize) {
    vector<uint8_t> output;

    if (codes.empty()) {
        return output;
    }

    vector<string> dict(256);

    for (uint32_t i = 0; i < 256; ++i) {
        dict[i] = string(1, static_cast<char>(i));
    }

    string previous = dict[codes[0]];

    for (unsigned char ch : previous) {
        output.push_back(static_cast<uint8_t>(ch));
    }

    for (size_t i = 1; i < codes.size(); ++i) {
        uint32_t code = codes[i];
        string entry;

        if (code < dict.size()) {
            entry = dict[code];
        } else {
            entry = previous + previous[0];
        }

        for (unsigned char ch : entry) {
            output.push_back(static_cast<uint8_t>(ch));
        }

        if (dict.size() < maxDictionarySize) {
            dict.push_back(previous + entry[0]);
        }

        previous = entry;
    }

    return output;
}