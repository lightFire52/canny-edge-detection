#ifndef CANNY_EDGE_DETECTION_UTIL_H
#define CANNY_EDGE_DETECTION_UTIL_H

#include <cstdint>
#include <vector>


inline int16_t clamp(const int val, const int16_t min, const int16_t max) {
    return val > 255 ? 255 : val < 0 ? 0 : val;
}

typedef std::vector<std::uint8_t> OutFrame; //TODO: rename
typedef std::vector<int16_t> Frame;
typedef std::vector<std::vector<int> > Kernel;
// typedef std::vector<std::byte> Kernel;

#endif //CANNY_EDGE_DETECTION_UTIL_H
