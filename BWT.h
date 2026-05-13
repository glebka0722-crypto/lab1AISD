#ifndef LAB1AISD_BWT_H
#define LAB1AISD_BWT_H

#endif //LAB1AISD_BWT_H

#pragma once

#include <cstdint>
#include <vector>

struct BWTBlock {
    std::vector<uint8_t> data;
    uint32_t primaryIndex{};
};

BWTBlock bwtTransform(const std::vector<uint8_t>& input);
std::vector<uint8_t> bwtInverse(const std::vector<uint8_t>& transformed, uint32_t primaryIndex);