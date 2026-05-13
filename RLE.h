#ifndef LAB1AISD_RLE_H
#define LAB1AISD_RLE_H

#endif //LAB1AISD_RLE_H

#pragma once

#include <cstdint>
#include <vector>

std::vector<uint8_t> rleCompress(const std::vector<uint8_t>& input);
std::vector<uint8_t> rleDecompress(const std::vector<uint8_t>& input);