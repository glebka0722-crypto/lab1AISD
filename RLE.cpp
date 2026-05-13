#include "rle.h"

using namespace std;

vector<uint8_t> rleCompress(const vector<uint8_t>& input) {
    vector<uint8_t> output;

    size_t pos = 0;

    while (pos < input.size()) {
        if (pos + 1 < input.size() && input[pos] == input[pos + 1]) {
            uint8_t value = input[pos];
            size_t runLength = 2;

            pos += 2;

            while (pos < input.size() && input[pos] == value && runLength < 128) {
                ++runLength;
                ++pos;
            }

            output.push_back(static_cast<uint8_t>(128 + runLength - 1));
            output.push_back(value);
        } else {
            vector<uint8_t> literalBlock;

            literalBlock.push_back(input[pos]);
            ++pos;

            while (pos < input.size() && literalBlock.size() < 128) {
                if (pos + 1 < input.size() && input[pos] == input[pos + 1]) {
                    break;
                }

                literalBlock.push_back(input[pos]);
                ++pos;
            }

            output.push_back(static_cast<uint8_t>(literalBlock.size() - 1));
            output.insert(output.end(), literalBlock.begin(), literalBlock.end());
        }
    }

    return output;
}

vector<uint8_t> rleDecompress(const vector<uint8_t>& input) {
    vector<uint8_t> output;

    size_t pos = 0;

    while (pos < input.size()) {
        uint8_t flag = input[pos++];

        if (flag >= 128) {
            const size_t count = static_cast<size_t>(flag) - 128 + 1;
            const uint8_t value = input[pos++];

            output.insert(output.end(), count, value);
        } else {
            const size_t count = static_cast<size_t>(flag) + 1;

            output.insert(output.end(),
                          input.begin() + static_cast<long long>(pos),
                          input.begin() + static_cast<long long>(pos + count));

            pos += count;
        }
    }

    return output;
}