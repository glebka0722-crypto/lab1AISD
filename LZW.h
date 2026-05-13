#ifndef LAB1AISD_LZW_H
#define LAB1AISD_LZW_H

#endif //LAB1AISD_LZW_H

#pragma once

#include <cstdint>
#include <vector>

std::vector<uint32_t> lzwEncode(const std::vector<uint8_t>& input,
                                size_t maxDictionarySize = 4096);

std::vector<uint8_t> lzwDecode(const std::vector<uint32_t>& codes,
                               size_t maxDictionarySize = 4096);