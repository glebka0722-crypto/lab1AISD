#ifndef LAB1AISD_LZ77_H
#define LAB1AISD_LZ77_H

#endif //LAB1AISD_LZ77_H

#pragma once

#include <cstdint>
#include <vector>

struct LZ77Token {
    uint16_t offset{};
    uint16_t length{};
    uint8_t next{};
    bool hasNext{};
};

std::vector<LZ77Token> lz77Encode(const std::vector<uint8_t>& input,
                                  size_t windowSize = 4096,
                                  size_t lookaheadSize = 255);

std::vector<uint8_t> lz77Decode(const std::vector<LZ77Token>& tokens);