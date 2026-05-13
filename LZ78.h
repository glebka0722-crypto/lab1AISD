#ifndef LAB1AISD_LZ78_H
#define LAB1AISD_LZ78_H

#endif //LAB1AISD_LZ78_H

#pragma once

#include <cstdint>
#include <vector>

struct LZ78Token {
    uint32_t index{};
    uint8_t next{};
    bool hasNext{};
};

std::vector<LZ78Token> lz78Encode(const std::vector<uint8_t>& input);
std::vector<uint8_t> lz78Decode(const std::vector<LZ78Token>& tokens);