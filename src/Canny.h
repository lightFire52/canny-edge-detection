#pragma once
#include "util.h"
#include <vector>

#ifndef CANNY_EDGE_DETECTION_CANNY_H
#define CANNY_EDGE_DETECTION_CANNY_H

class Canny {
public:
    Canny(int width, int height, int low_threshold, int high_threshold);

    [[nodiscard]] Frame process_frame(const Frame &input_frame) const;

private:
    const int width;
    const int height;
    int low_threshold;
    int high_threshold;

    const Kernel gaussian_kernel = {
        {1, 2, 1},
        {2, 4, 2},
        {1, 2, 1}
    };

    const Kernel sobel_kernel_x = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1},
    };

    const Kernel sobel_kernel_y = {
        {-1, -2, -1},
        {0, 0, 0},
        {1, 2, 1},
    };

    [[nodiscard]] Frame convert_to_grayscale(const Frame &input_frame) const;

    [[nodiscard]] Frame convolution(const Frame &input_frame, const Kernel &kernel) const;

    [[nodiscard]] std::pair<Frame, std::vector<double> > sobel(const Frame &input_frame) const;

    [[nodiscard]] Frame non_maximum_suppression(const Frame &magnitude, const std::vector<double> &direction) const;

    [[nodiscard]] Frame double_threshold(const Frame &input_frame, int low_threshold, int high_threshold) const;

    [[nodiscard]] Frame hysteresis(const Frame &input_frame, const std::vector<double> &dir) const;
};

#endif //CANNY_EDGE_DETECTION_CANNY_H
