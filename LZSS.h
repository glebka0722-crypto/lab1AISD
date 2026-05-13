#ifndef LAB1AISD_LZSS_H
#define LAB1AISD_LZSS_H

#endif //LAB1AISD_LZSS_H

#pragma once

#include <cstdint>
#include <vector>

struct LZSSToken {
    bool isMatch{};
    uint16_t offset{};
    uint16_t length{};
    uint8_t literal{};
};

std::vector<LZSSToken> lzssEncode(const std::vector<uint8_t>& input,
                                  size_t windowSize = 4096,
                                  size_t lookaheadSize = 255,
                                  size_t minMatch = 3);

std::vector<uint8_t> lzssDecode(const std::vector<LZSSToken>& tokens);