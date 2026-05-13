#ifndef LAB1AISD_HA_H
#define LAB1AISD_HA_H

#endif //LAB1AISD_HA_H

#pragma once

#include <cstdint>
#include <vector>

std::vector<uint8_t> huffmanCompress(const std::vector<uint8_t>& input);
std::vector<uint8_t> huffmanDecompress(const std::vector<uint8_t>& input);