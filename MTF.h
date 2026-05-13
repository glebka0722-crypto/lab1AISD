#ifndef LAB1AISD_MTF_H
#define LAB1AISD_MTF_H

#endif //LAB1AISD_MTF_H

#pragma once

#include <cstdint>
#include <vector>

std::vector<uint8_t> mtfEncode(const std::vector<uint8_t>& input);
std::vector<uint8_t> mtfDecode(const std::vector<uint8_t>& input);