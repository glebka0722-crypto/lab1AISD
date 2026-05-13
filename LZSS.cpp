#include "lzss.h"

using namespace std;

vector<LZSSToken> lzssEncode(const vector<uint8_t>& input,
                             size_t windowSize,
                             size_t lookaheadSize,
                             size_t minMatch) {
    vector<LZSSToken> tokens;

    size_t i = 0;

    while (i < input.size()) {
        size_t bestLength = 0;
        size_t bestOffset = 0;

        const size_t start = (i > windowSize) ? (i - windowSize) : 0;

        for (size_t j = start; j < i; ++j) {
            size_t length = 0;

            while (length < lookaheadSize &&
                   i + length < input.size() &&
                   input[j + length] == input[i + length]) {

                ++length;

                if (j + length >= input.size()) {
                    break;
                }
            }

            if (length > bestLength) {
                bestLength = length;
                bestOffset = i - j;
            }
        }

        if (bestLength >= minMatch) {
            tokens.push_back({
                                     true,
                                     static_cast<uint16_t>(bestOffset),
                                     static_cast<uint16_t>(bestLength),
                                     0
                             });

            i += bestLength;
        } else {
            tokens.push_back({
                                     false,
                                     0,
                                     0,
                                     input[i]
                             });

            ++i;
        }
    }

    return tokens;
}

vector<uint8_t> lzssDecode(const vector<LZSSToken>& tokens) {
    vector<uint8_t> output;

    for (const auto& token : tokens) {
        if (!token.isMatch) {
            output.push_back(token.literal);
        } else {
            const size_t start = output.size() - token.offset;

            for (size_t i = 0; i < token.length; ++i) {
                output.push_back(output[start + i]);
            }
        }
    }

    return output;
}