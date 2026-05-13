#include "lz78.h"

#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

vector<LZ78Token> lz78Encode(const vector<uint8_t>& input) {
    vector<LZ78Token> tokens;

    unordered_map<string, uint32_t> dict;
    dict[""] = 0;

    uint32_t nextIndex = 1;
    string current;

    for (uint8_t byte : input) {
        string extended = current + static_cast<char>(byte);

        if (dict.find(extended) != dict.end()) {
            current = extended;
        } else {
            tokens.push_back({dict[current], byte, true});
            dict[extended] = nextIndex++;
            current.clear();
        }
    }

    if (!current.empty()) {
        tokens.push_back({dict[current], 0, false});
    }

    return tokens;
}

vector<uint8_t> lz78Decode(const vector<LZ78Token>& tokens) {
    vector<uint8_t> output;

    vector<string> dict;
    dict.push_back("");

    for (const auto& token : tokens) {
        string entry = dict[token.index];

        if (token.hasNext) {
            entry.push_back(static_cast<char>(token.next));
            dict.push_back(entry);
        }

        for (unsigned char ch : entry) {
            output.push_back(static_cast<uint8_t>(ch));
        }
    }

    return output;
}