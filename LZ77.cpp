#include "lz77.h"

using namespace std;

vector<LZ77Token> lz77Encode(const vector<uint8_t>& input,
                             size_t windowSize,
                             size_t lookaheadSize) {
    vector<LZ77Token> tokens;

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

        LZ77Token token{};

        token.offset = static_cast<uint16_t>(bestOffset);
        token.length = static_cast<uint16_t>(bestLength);

        if (i + bestLength < input.size()) {
            token.next = input[i + bestLength];
            token.hasNext = true;

            i += bestLength + 1;
        } else {
            token.next = 0;
            token.hasNext = false;

            i += bestLength;
        }

        tokens.push_back(token);
    }

    return tokens;
}

vector<uint8_t> lz77Decode(const vector<LZ77Token>& tokens) {
    vector<uint8_t> output;

    for (const auto& token : tokens) {
        if (token.length > 0) {
            const size_t start = output.size() - token.offset;

            for (size_t i = 0; i < token.length; ++i) {
                output.push_back(output[start + i]);
            }
        }

        if (token.hasNext) {
            output.push_back(token.next);
        }
    }

    return output;
}